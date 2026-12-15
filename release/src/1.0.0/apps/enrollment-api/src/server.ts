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
    const operatorIdInput = req.body.operator.id;
    if (operatorIdInput !== undefined &&
        (typeof operatorIdInput !== "string" || !/^\d+$/.test(operatorIdInput))) {
      res.status(400).json({ error: { code: "INVALID_OPERATOR_ID", message: "operator.id must be a numeric string." } });
      return;
    }
    const fingerPosition = req.body.finger_position;
    if (fingerPosition !== "RIGHT_THUMB" && fingerPosition !== "LEFT_THUMB") {
      res.status(400).json({ error: { code: "INVALID_FINGER_POSITION", message: "finger_position must be RIGHT_THUMB or LEFT_THUMB." } });
      return;
    }
    if (operatorIdInput === undefined && fingerPosition !== "RIGHT_THUMB") {
      res.status(409).json({ error: { code: "RIGHT_THUMB_REQUIRED", message: "The first fingerprint for a new operator must be RIGHT_THUMB." } });
      return;
    }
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

    let operatorId: string;
    if (typeof operatorIdInput === "string") {
      const [operatorRows] = await connection.execute(
        "SELECT id, operator_name, sim_valid_until, status FROM enrollment_operators WHERE id = ? FOR UPDATE",
        [operatorIdInput],
      );
      const existing = (operatorRows as Array<Record<string, unknown>>)[0];
      if (!existing) {
        await connection.rollback();
        res.status(404).json({ error: { code: "OPERATOR_NOT_FOUND", message: "The existing operator record was not found." } });
        return;
      }
      if (existing.operator_name !== operatorName ||
          String(existing.sim_valid_until).slice(0, 10) !== simValidUntil) {
        await connection.rollback();
        res.status(409).json({ error: { code: "OPERATOR_METADATA_MISMATCH", message: "Operator name and SIM validity must match the first fingerprint enrollment." } });
        return;
      }
      if (existing.status !== "active") {
        await connection.rollback();
        res.status(409).json({ error: { code: "OPERATOR_NOT_ACTIVE", message: "This operator is not active." } });
        return;
      }
      operatorId = operatorIdInput;
    } else {
      const [operatorResult] = await connection.execute(
        "INSERT INTO enrollment_operators (operator_name, sim_valid_until, status, enrollment_status) VALUES (?, ?, 'active', 'incomplete')",
        [operatorName, simValidUntil],
      );
      operatorId = String((operatorResult as { insertId: number | bigint }).insertId);
    }

    const [duplicateRows] = await connection.execute(
      "SELECT id FROM biometric_templates WHERE operator_id = ? AND finger_position = ? LIMIT 1",
      [operatorId, fingerPosition],
    );
    if ((duplicateRows as Array<Record<string, unknown>>).length > 0) {
      await connection.rollback();
      res.status(409).json({ error: { code: "FINGER_ALREADY_ENROLLED", message: "This finger position is already registered for the operator." } });
      return;
    }
    if (fingerPosition === "LEFT_THUMB") {
      const [rightRows] = await connection.execute(
        "SELECT id FROM biometric_templates WHERE operator_id = ? AND finger_position = 'RIGHT_THUMB' LIMIT 1",
        [operatorId],
      );
      if ((rightRows as Array<Record<string, unknown>>).length === 0) {
        await connection.rollback();
        res.status(409).json({ error: { code: "RIGHT_THUMB_REQUIRED", message: "RIGHT_THUMB must be stored before LEFT_THUMB." } });
        return;
      }
    }

    const [templateResult] = await connection.execute(
      "INSERT INTO biometric_templates (operator_id, finger_position, sensor_model, template_format, template_length, template_data, sha256, crc32, source_device_id, source_slot) VALUES (?, ?, 'GROW-R503', ?, ?, ?, ?, ?, ?, ?)",
      [
        operatorId,
        fingerPosition,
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

    const [countRows] = await connection.execute(
      "SELECT COUNT(*) AS fingerprint_count FROM biometric_templates WHERE operator_id = ?",
      [operatorId],
    );
    const fingerprintCount = Number((countRows as Array<{ fingerprint_count: number | string }>)[0]?.fingerprint_count ?? 0);
    const enrollmentStatus = fingerprintCount >= 2 ? "complete" : "incomplete";
    if (enrollmentStatus === "complete") {
      await connection.execute(
        "UPDATE enrollment_operators SET enrollment_status = 'complete' WHERE id = ?",
        [operatorId],
      );
    }

    const auditDetails = JSON.stringify({
      finger_position: fingerPosition,
      fingerprint_count: fingerprintCount,
      enrollment_status: enrollmentStatus,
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
        operator: {
          id: operatorId,
          name: operatorName,
          sim_valid_until: simValidUntil,
          status: "active",
          enrollment_status: enrollmentStatus,
          fingerprint_count: fingerprintCount,
        },
        template: {
          id: templateId,
          finger_position: fingerPosition,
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


app.post("/api/v1/enrollments/batch", async (req: Request, res: Response, next: NextFunction) => {
  const templateBytes: Buffer[] = [];
  let connection: Awaited<ReturnType<typeof pool.getConnection>> | undefined;
  try {
    if (!isObject(req.body) || !isObject(req.body.operator) ||
        !Array.isArray(req.body.templates) || req.body.templates.length !== 2 ||
        typeof req.body.request_id !== "string" ||
        !/^[0-9a-f]{8}-[0-9a-f]{4}-[1-8][0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}$/i.test(req.body.request_id)) {
      res.status(400).json({ error: { code: "INVALID_BATCH_REQUEST", message: "Batch request requires operator, exactly two templates and a UUID request_id." } });
      return;
    }

    const operatorName = parseOperatorName(req.body.operator.name);
    const simValidUntil = parseDateOnly(req.body.operator.sim_valid_until);
    const positions = ["RIGHT_THUMB", "LEFT_THUMB"];
    const prepared = req.body.templates.map((item: unknown, index: number) => {
      if (!isObject(item) || item.finger_position !== positions[index] ||
          !isObject(item.source) || !isObject(item.template)) {
        throw new Error("templates must contain RIGHT_THUMB followed by LEFT_THUMB, each with source and template metadata.");
      }
      const source = parseSource(item.source);
      if (source.slot < 3) throw new Error("Temporary source slots must be 3 or higher.");
      const input = item.template;
      const verified = decodeAndVerifyTemplate({
        encoding: input.encoding,
        data: input.data,
        length: input.length,
        format: input.format,
        crc32: input.crc32,
        sha256: input.sha256,
      });
      templateBytes.push(verified.bytes);
      return { fingerPosition: positions[index]!, source, verified };
    });
    if (prepared[0]!.source.slot === prepared[1]!.source.slot) {
      throw new Error("RIGHT_THUMB and LEFT_THUMB must use different temporary sensor slots.");
    }

    connection = await pool.getConnection();
    await connection.beginTransaction();

    // A stable client request_id makes retries safe if the first response was lost.
    const [priorRows] = await connection.execute(
      "SELECT operator_id FROM enrollment_audit_logs WHERE request_id = ? AND event_type = 'ENROLLMENT_BATCH_STORED' LIMIT 1",
      [req.body.request_id],
    );
    const prior = (priorRows as Array<{ operator_id: number | string | null }>)[0];
    if (prior?.operator_id !== null && prior?.operator_id !== undefined) {
      const operatorId = String(prior.operator_id);
      const [operatorRows] = await connection.execute(
        "SELECT CAST(id AS CHAR) AS id, operator_name AS name, sim_valid_until, status, enrollment_status, (SELECT COUNT(*) FROM biometric_templates WHERE operator_id = enrollment_operators.id) AS fingerprint_count FROM enrollment_operators WHERE id = ?",
        [operatorId],
      );
      const [templateRows] = await connection.execute(
        "SELECT CAST(id AS CHAR) AS id, finger_position, sensor_model, template_format AS format, template_length AS length, HEX(sha256) AS sha256, crc32, source_device_id, source_slot FROM biometric_templates WHERE operator_id = ? ORDER BY FIELD(finger_position, 'RIGHT_THUMB', 'LEFT_THUMB')",
        [operatorId],
      );
      await connection.commit();
      res.status(200).json({ data: { request_id: req.body.request_id, operator: (operatorRows as unknown[])[0], templates: templateRows, idempotent_replay: true } });
      return;
    }

    const [operatorResult] = await connection.execute(
      "INSERT INTO enrollment_operators (operator_name, sim_valid_until, status, enrollment_status) VALUES (?, ?, 'active', 'incomplete')",
      [operatorName, simValidUntil],
    );
    const operatorId = String((operatorResult as { insertId: number | bigint }).insertId);
    const storedTemplates: Array<Record<string, unknown>> = [];

    for (let index = 0; index < prepared.length; index += 1) {
      const item = prepared[index]!;
      const [insertResult] = await connection.execute(
        "INSERT INTO biometric_templates (operator_id, finger_position, sensor_model, template_format, template_length, template_data, sha256, crc32, source_device_id, source_slot) VALUES (?, ?, 'GROW-R503', ?, ?, ?, ?, ?, ?, ?)",
        [
          operatorId,
          item.fingerPosition,
          R503_TEMPLATE_FORMAT,
          R503_TEMPLATE_LENGTH,
          item.verified.bytes,
          Buffer.from(item.verified.sha256, "hex"),
          item.verified.crc32,
          item.source.deviceId,
          item.source.slot,
        ],
      );
      storedTemplates.push({
        id: String((insertResult as { insertId: number | bigint }).insertId),
        finger_position: item.fingerPosition,
        sensor_model: "GROW-R503",
        format: R503_TEMPLATE_FORMAT,
        length: R503_TEMPLATE_LENGTH,
        crc32: item.verified.crc32,
        sha256: item.verified.sha256,
        source_device_id: item.source.deviceId,
        source_slot: item.source.slot,
      });
    }

    const [countRows] = await connection.execute(
      "SELECT COUNT(*) AS fingerprint_count FROM biometric_templates WHERE operator_id = ?",
      [operatorId],
    );
    const fingerprintCount = Number((countRows as Array<{ fingerprint_count: number | string }>)[0]?.fingerprint_count ?? 0);
    if (fingerprintCount !== 2) throw new Error("Batch persistence did not produce exactly two templates.");
    await connection.execute(
      "UPDATE enrollment_operators SET enrollment_status = 'complete' WHERE id = ?",
      [operatorId],
    );

    const auditDetails = JSON.stringify({
      enrollment_mode: "TWO_FINGER_BATCH",
      finger_positions: storedTemplates.map((item) => item.finger_position),
      templates: prepared.map((item) => ({
        finger_position: item.fingerPosition,
        source_slot: item.source.slot,
        template_format: R503_TEMPLATE_FORMAT,
        template_length: R503_TEMPLATE_LENGTH,
        crc32: item.verified.crc32,
        sha256: item.verified.sha256,
        integrity_verified: true,
      })),
      fingerprint_count: 2,
      enrollment_status: "complete",
    });
    await connection.execute(
      "INSERT INTO enrollment_audit_logs (event_type, operator_id, template_id, source_device_id, source_slot, request_id, details) VALUES ('ENROLLMENT_BATCH_STORED', ?, NULL, NULL, NULL, ?, ?)",
      [operatorId, req.body.request_id, auditDetails],
    );

    await connection.commit();
    res.status(201).json({
      data: {
        request_id: req.body.request_id,
        operator: {
          id: operatorId,
          name: operatorName,
          sim_valid_until: simValidUntil,
          status: "active",
          enrollment_status: "complete",
          fingerprint_count: 2,
        },
        templates: storedTemplates.map((item) => ({ ...item, id: String(item.id) })),
        idempotent_replay: false,
      },
    });
  } catch (error) {
    if (connection) await connection.rollback();
    if (error instanceof Error) {
      const validationMessages = [
        "operator.", "sim_valid_until", "source.", "Template", "template ",
        "Unsupported fingerprint", "Decoded template", "Template Base64",
        "templates must", "Temporary source slots", "RIGHT_THUMB and LEFT_THUMB",
        "Batch persistence",
      ];
      if (validationMessages.some((prefix) => error.message.startsWith(prefix))) {
        res.status(400).json({ error: { code: "VALIDATION_ERROR", message: error.message } });
        return;
      }
    }
    next(error);
  } finally {
    for (const bytes of templateBytes) bytes.fill(0);
    connection?.release();
  }
});

app.get("/api/v1/enrollments/batch/:requestId", async (req: Request, res: Response, next: NextFunction) => {
  // Metadata-only recovery lookup; never returns biometric payload bytes.
  try {
    const requestIdParam = req.params.requestId;
    const requestId = typeof requestIdParam === "string" ? requestIdParam : "";
    if (!/^[0-9a-f]{8}-[0-9a-f]{4}-[1-8][0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}$/i.test(requestId)) {
      res.status(400).json({ error: { code: "INVALID_REQUEST_ID", message: "Batch request ID must be a UUID." } });
      return;
    }
    const [auditRows] = await pool.execute(
      "SELECT operator_id FROM enrollment_audit_logs WHERE request_id = ? AND event_type = 'ENROLLMENT_BATCH_STORED' LIMIT 1",
      [requestId],
    );
    const audit = (auditRows as Array<{ operator_id: number | string | null }>)[0];
    if (audit?.operator_id === null || audit?.operator_id === undefined) {
      res.status(404).json({ error: { code: "BATCH_NOT_FOUND", message: "No committed batch matches this request ID." } });
      return;
    }
    const operatorId = String(audit.operator_id);
    const [operatorRows] = await pool.execute(
      "SELECT CAST(id AS CHAR) AS id, operator_name AS name, sim_valid_until, status, enrollment_status, (SELECT COUNT(*) FROM biometric_templates WHERE operator_id = enrollment_operators.id) AS fingerprint_count FROM enrollment_operators WHERE id = ?",
      [operatorId],
    );
    const [templateRows] = await pool.execute(
      "SELECT CAST(id AS CHAR) AS id, finger_position, sensor_model, template_format AS format, template_length AS length, HEX(sha256) AS sha256, crc32, source_device_id, source_slot FROM biometric_templates WHERE operator_id = ? ORDER BY FIELD(finger_position, 'RIGHT_THUMB', 'LEFT_THUMB')",
      [operatorId],
    );
    res.json({ data: { request_id: requestId, operator: (operatorRows as unknown[])[0], templates: templateRows, idempotent_replay: true } });
  } catch (error) {
    next(error);
  }
});

app.get("/api/v1/enrollments", async (_req, res, next) => {
  try {
    const [rows] = await pool.execute(
      `SELECT o.id AS operator_id, o.operator_name, o.sim_valid_until, o.status,
              o.enrollment_status, o.created_at, COUNT(t.id) AS template_count,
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
      "SELECT id AS operator_id, operator_name, sim_valid_until, status, enrollment_status, created_at, updated_at FROM enrollment_operators WHERE id = ?",
      [id],
    );
    const operatorRows = operators as Array<Record<string, unknown>>;
    if (operatorRows.length === 0) {
      res.status(404).json({ error: { code: "NOT_FOUND", message: "Enrollment was not found." } });
      return;
    }
    const [templates] = await pool.execute(
      "SELECT id AS template_id, finger_position, sensor_model, template_format, template_length, HEX(sha256) AS sha256, crc32, source_device_id, source_slot, created_at FROM biometric_templates WHERE operator_id = ? ORDER BY FIELD(finger_position, 'RIGHT_THUMB', 'LEFT_THUMB')",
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
      "SELECT id, finger_position, template_data, template_length, template_format, HEX(sha256) AS sha256, crc32 FROM biometric_templates WHERE operator_id = ? AND (? IS NULL OR finger_position = ?) ORDER BY FIELD(finger_position, 'RIGHT_THUMB', 'LEFT_THUMB') LIMIT 1",
      [id, typeof req.query.finger_position === "string" ? req.query.finger_position : null, typeof req.query.finger_position === "string" ? req.query.finger_position : null],
    );
    const templateRows = rows as Array<{
      id: number;
      finger_position: "RIGHT_THUMB" | "LEFT_THUMB";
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
        finger_position: row.finger_position,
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
