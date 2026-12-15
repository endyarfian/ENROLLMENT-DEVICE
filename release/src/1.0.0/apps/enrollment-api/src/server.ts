import "dotenv/config";
import { randomUUID } from "node:crypto";
import cors from "cors";
import express, { type NextFunction, type Request, type Response } from "express";
import { pool } from "./db.js";
import {
  decodeAndVerifyTemplate,
  R503_TEMPLATE_FORMAT,
  R503_TEMPLATE_LENGTH,
} from "./integrity.js";

const app = express();
const host = process.env.API_HOST ?? "127.0.0.1";
const port = Number(process.env.API_PORT ?? 3001);
const allowedOrigin = process.env.WEB_ORIGIN ?? "http://localhost:5173";

app.disable("x-powered-by");
app.use(cors({ origin: allowedOrigin.split(",").map((value) => value.trim()), methods: ["GET", "POST"] }));
app.use(express.json({ limit: "12kb" }));

type JsonObject = Record<string, unknown>;

function isObject(value: unknown): value is JsonObject {
  return typeof value === "object" && value !== null && !Array.isArray(value);
}

function parseDateOnly(value: unknown): string {
  if (typeof value !== "string" || !/^\d{4}-\d{2}-\d{2}$/.test(value)) {
    throw new Error("sim_valid_until must use YYYY-MM-DD format.");
  }
  const [year, month, day] = value.split("-").map(Number);
  const date = new Date(Date.UTC(year!, month! - 1, day!));
  if (date.getUTCFullYear() !== year || date.getUTCMonth() !== month! - 1 || date.getUTCDate() !== day) {
    throw new Error("sim_valid_until is not a valid calendar date.");
  }
  return value;
}

function parseOperatorName(value: unknown): string {
  if (typeof value !== "string") throw new Error("operator.name is required.");
  const name = value.trim();
  if (name.length < 2 || name.length > 120) {
    throw new Error("operator.name must contain 2 to 120 characters.");
  }
  return name;
}

function parseSource(source: unknown): { deviceId: string | null; slot: number } {
  if (!isObject(source)) throw new Error("source metadata is required.");
  const deviceId = source.device_id;
  if (deviceId !== undefined && deviceId !== null &&
      (typeof deviceId !== "string" || deviceId.length > 64)) {
    throw new Error("source.device_id must be a string of at most 64 characters.");
  }
  const slot = source.slot;
  if (!Number.isInteger(slot) || Number(slot) < 1 || Number(slot) > 200) {
    throw new Error("source.slot must be an integer between 1 and 200.");
  }
  return { deviceId: typeof deviceId === "string" && deviceId.trim() ? deviceId.trim() : null, slot: Number(slot) };
}

app.get("/health", async (_req, res, next) => {
  try {
    await pool.query("SELECT 1");
    res.json({ status: "ok", service: "atomic-enrollment-api", database: "connected" });
  } catch (error) {
    next(error);
  }
});

app.post("/api/v1/enrollments", async (req: Request, res: Response, next: NextFunction) => {
  let templateBytes: Buffer | undefined;
  let connection: Awaited<ReturnType<typeof pool.getConnection>> | undefined;
  try {
    if (!isObject(req.body) || !isObject(req.body.operator) ||
        !isObject(req.body.source) || !isObject(req.body.template)) {
      res.status(400).json({ error: { code: "INVALID_REQUEST", message: "Request must include operator, source and template objects." } });
      return;
    }

    const operatorName = parseOperatorName(req.body.operator.name);
    const simValidUntil = parseDateOnly(req.body.operator.sim_valid_until);
    const source = parseSource(req.body.source);
    const templateInput = req.body.template;
    const verified = decodeAndVerifyTemplate({
      encoding: templateInput.encoding,
      data: templateInput.data,
      length: templateInput.length,
      format: templateInput.format,
      crc32: templateInput.crc32,
      sha256: templateInput.sha256,
    });
    templateBytes = verified.bytes;

    const requestId = randomUUID();
    connection = await pool.getConnection();
    await connection.beginTransaction();

    const [operatorResult] = await connection.execute(
      "INSERT INTO enrollment_operators (operator_name, sim_valid_until, status) VALUES (?, ?, 'active')",
      [operatorName, simValidUntil],
    );
    const operatorId = String((operatorResult as { insertId: number | bigint }).insertId);

    const [templateResult] = await connection.execute(
      "INSERT INTO biometric_templates (operator_id, sensor_model, template_format, template_length, template_data, sha256, crc32, source_device_id, source_slot) VALUES (?, 'GROW-R503', ?, ?, ?, ?, ?, ?, ?)",
      [
        operatorId,
        R503_TEMPLATE_FORMAT,
        R503_TEMPLATE_LENGTH,
        templateBytes,
        Buffer.from(verified.sha256, "hex"),
        verified.crc32,
        source.deviceId,
        source.slot,
      ],
    );
    const templateId = String((templateResult as { insertId: number | bigint }).insertId);

    const auditDetails = JSON.stringify({
      template_format: R503_TEMPLATE_FORMAT,
      template_length: R503_TEMPLATE_LENGTH,
      crc32: verified.crc32,
      sha256: verified.sha256,
      integrity_verified: true,
    });
    await connection.execute(
      "INSERT INTO enrollment_audit_logs (event_type, operator_id, template_id, source_device_id, source_slot, request_id, details) VALUES ('ENROLLMENT_STORED', ?, ?, ?, ?, ?, ?)",
      [operatorId, templateId, source.deviceId, source.slot, requestId, auditDetails],
    );

    await connection.commit();
    res.status(201).json({
      data: {
        request_id: requestId,
        operator: { id: operatorId, name: operatorName, sim_valid_until: simValidUntil, status: "active" },
        template: {
          id: templateId,
          sensor_model: "GROW-R503",
          format: R503_TEMPLATE_FORMAT,
          length: R503_TEMPLATE_LENGTH,
          crc32: verified.crc32,
          sha256: verified.sha256,
          source_device_id: source.deviceId,
          source_slot: source.slot,
        },
      },
    });
  } catch (error) {
    if (connection) await connection.rollback();
    if (error instanceof Error) {
      const validationMessages = [
        "operator.", "sim_valid_until", "source.", "Template", "template ",
        "Unsupported fingerprint", "Decoded template", "Template Base64",
      ];
      if (validationMessages.some((prefix) => error.message.startsWith(prefix))) {
        res.status(400).json({ error: { code: "VALIDATION_ERROR", message: error.message } });
        return;
      }
    }
    next(error);
  } finally {
    templateBytes?.fill(0);
    connection?.release();
  }
});

app.get("/api/v1/enrollments", async (_req, res, next) => {
  try {
    const [rows] = await pool.execute(
      `SELECT o.id AS operator_id, o.operator_name, o.sim_valid_until, o.status,
              o.created_at, COUNT(t.id) AS template_count,
              MAX(t.created_at) AS latest_template_at
         FROM enrollment_operators o
         LEFT JOIN biometric_templates t ON t.operator_id = o.id
        GROUP BY o.id
        ORDER BY o.created_at DESC
        LIMIT 100`,
    );
    res.json({ data: rows });
  } catch (error) {
    next(error);
  }
});

app.get("/api/v1/enrollments/:id", async (req, res, next) => {
  try {
    const id = req.params.id;
    if (!/^\d+$/.test(id)) {
      res.status(400).json({ error: { code: "INVALID_ID", message: "Enrollment ID must be numeric." } });
      return;
    }
    const [operators] = await pool.execute(
      "SELECT id AS operator_id, operator_name, sim_valid_until, status, created_at, updated_at FROM enrollment_operators WHERE id = ?",
      [id],
    );
    const operatorRows = operators as Array<Record<string, unknown>>;
    if (operatorRows.length === 0) {
      res.status(404).json({ error: { code: "NOT_FOUND", message: "Enrollment was not found." } });
      return;
    }
    const [templates] = await pool.execute(
      "SELECT id AS template_id, sensor_model, template_format, template_length, HEX(sha256) AS sha256, crc32, source_device_id, source_slot, created_at FROM biometric_templates WHERE operator_id = ? ORDER BY created_at DESC",
      [id],
    );
    res.json({ data: { operator: operatorRows[0], templates } });
  } catch (error) {
    next(error);
  }
});

app.get("/api/v1/enrollments/:id/template", async (req, res, next) => {
  try {
    const id = req.params.id;
    if (!/^\d+$/.test(id)) {
      res.status(400).json({ error: { code: "INVALID_ID", message: "Template ID must be numeric." } });
      return;
    }
    const [rows] = await pool.execute(
      "SELECT id, template_data, template_length, template_format, HEX(sha256) AS sha256, crc32 FROM biometric_templates WHERE operator_id = ? ORDER BY created_at DESC LIMIT 1",
      [id],
    );
    const templateRows = rows as Array<{
      id: number;
      template_data: Buffer;
      template_length: number;
      template_format: string;
      sha256: string;
      crc32: string;
    }>;
    const row = templateRows[0];
    if (!row) {
      res.status(404).json({ error: { code: "NOT_FOUND", message: "Template was not found." } });
      return;
    }
    res.json({
      data: {
        template_id: String(row.id),
        encoding: "base64",
        length: row.template_length,
        format: row.template_format,
        data: row.template_data.toString("base64"),
        sha256: row.sha256,
        crc32: row.crc32,
      },
    });
  } catch (error) {
    next(error);
  }
});

app.use((error: unknown, _req: Request, res: Response, _next: NextFunction) => {
  // Never log request bodies or database values: they may contain biometric data.
  const message = error instanceof Error ? error.message : "Unexpected server error.";
  process.stderr.write(`[API ERROR] ${message}\n`);
  res.status(500).json({ error: { code: "INTERNAL_ERROR", message: "The API could not complete the request." } });
});

app.listen(port, host, () => {
  process.stdout.write(`A.T.O.M. Enrollment API listening at http://${host}:${port}\n`);
});
