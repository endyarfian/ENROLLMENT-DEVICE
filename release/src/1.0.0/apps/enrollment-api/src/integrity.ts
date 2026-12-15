import { createHash } from "node:crypto";

export const R503_TEMPLATE_LENGTH = 1536;
export const R503_TEMPLATE_FORMAT = "r503-template-1536-byte-v1";

export function calculateCrc32(bytes: Buffer): string {
  let crc = 0xffffffff;
  for (const byte of bytes) {
    crc ^= byte;
    for (let bit = 0; bit < 8; bit += 1) {
      crc = (crc >>> 1) ^ ((crc & 1) ? 0xedb88320 : 0);
    }
  }
  return ((crc ^ 0xffffffff) >>> 0).toString(16).padStart(8, "0").toUpperCase();
}

export function calculateSha256(bytes: Buffer): string {
  return createHash("sha256").update(bytes).digest("hex").toUpperCase();
}

export function decodeAndVerifyTemplate(input: {
  encoding: unknown;
  data: unknown;
  length: unknown;
  format: unknown;
  crc32: unknown;
  sha256: unknown;
}): { bytes: Buffer; crc32: string; sha256: string } {
  if (input.encoding !== "base64" || typeof input.data !== "string") {
    throw new Error("Template encoding must be base64.");
  }
  if (input.format !== R503_TEMPLATE_FORMAT) {
    throw new Error("Unsupported fingerprint template format.");
  }
  if (input.length !== R503_TEMPLATE_LENGTH) {
    throw new Error("Template length metadata must be 1536 bytes.");
  }
  if (!/^(?:[A-Za-z0-9+/]{4})*(?:[A-Za-z0-9+/]{2}==|[A-Za-z0-9+/]{3}=)?$/.test(input.data)) {
    throw new Error("Template Base64 data is malformed.");
  }

  const bytes = Buffer.from(input.data, "base64");
  if (bytes.length !== R503_TEMPLATE_LENGTH || bytes.toString("base64") !== input.data) {
    throw new Error("Decoded template must contain exactly 1536 bytes of canonical Base64.");
  }

  const crc32 = calculateCrc32(bytes);
  const sha256 = calculateSha256(bytes);
  const suppliedCrc = typeof input.crc32 === "string"
    ? input.crc32.replace(/^0x/i, "").toUpperCase()
    : "";
  const suppliedSha = typeof input.sha256 === "string" ? input.sha256.toUpperCase() : "";

  if (!/^[0-9A-F]{8}$/.test(suppliedCrc) || suppliedCrc !== crc32) {
    throw new Error("Template CRC32 verification failed.");
  }
  if (!/^[0-9A-F]{64}$/.test(suppliedSha) || suppliedSha !== sha256) {
    throw new Error("Template SHA-256 verification failed.");
  }

  return { bytes, crc32, sha256 };
}
