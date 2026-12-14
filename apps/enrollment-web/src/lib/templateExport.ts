import type { EnrollmentSerialClient, ProtocolResponse } from "./protocol";

export interface ExportMetadata {
  slot: number;
  transfer_id: number;
  template_length: number;
  sensor_packet_payload_size: number;
  sensor_packet_count: number;
  chunk_size: number;
  chunk_count: number;
  template_format: string;
  encoding: string;
  crc32: number;
  read_only: boolean;
}

interface TemplateChunk {
  transfer_id: number;
  chunk_index: number;
  offset: number;
  chunk_length: number;
  chunk_base64: string;
}

export interface VerifiedTemplate {
  metadata: ExportMetadata;
  bytes: Uint8Array;
  crc32Hex: string;
  sha256Hex: string;
}

function crc32(bytes: Uint8Array): number {
  let crc = 0xffffffff;
  for (const byte of bytes) {
    crc ^= byte;
    for (let bit = 0; bit < 8; bit++) {
      crc = (crc >>> 1) ^ ((crc & 1) ? 0xedb88320 : 0);
    }
  }
  return (crc ^ 0xffffffff) >>> 0;
}

function decodeBase64Strict(value: unknown): Uint8Array {
  if (typeof value !== "string" || value.length === 0 || value.length % 4 !== 0 ||
      !/^(?:[A-Za-z0-9+/]{4})*(?:[A-Za-z0-9+/]{2}==|[A-Za-z0-9+/]{3}=)?$/.test(value)) {
    throw new Error("Format Base64 chunk tidak valid.");
  }
  const binary = atob(value);
  const output = new Uint8Array(binary.length);
  for (let index = 0; index < binary.length; index++) output[index] = binary.charCodeAt(index);
  return output;
}

function requireObject<T>(response: ProtocolResponse<T>): T {
  if (response.status !== "ok") throw new Error("Perintah perangkat gagal.");
  return response.data;
}

export async function exportStoredTemplate(
  client: EnrollmentSerialClient,
  slot: number
): Promise<VerifiedTemplate> {
  let transferId: number | null = null;
  let assembled: Uint8Array | null = null;
  let completed = false;

  try {
    const start: ProtocolResponse<ExportMetadata> =
      await client.sendCommand<ExportMetadata>("EXPORT_TEMPLATE", { slot }, 30000);
    const metadata = requireObject(start);
    transferId = Number(metadata.transfer_id) >>> 0;

    if (metadata.slot !== slot || !transferId ||
        metadata.template_length !== 1536 ||
        metadata.chunk_size !== 384 || metadata.chunk_count !== 4 ||
        metadata.template_format !== "r503-template-1536-byte-v1" ||
        metadata.encoding !== "base64-per-chunk" ||
        metadata.read_only !== true) {
      throw new Error("Metadata ekspor tidak sesuai kontrak P8.");
    }

    assembled = new Uint8Array(metadata.template_length);
    for (let index = 0; index < metadata.chunk_count; index++) {
      const response: ProtocolResponse<TemplateChunk> =
        await client.sendCommand<TemplateChunk>("READ_TEMPLATE_CHUNK", {
          transfer_id: transferId,
          chunk_index: index
        }, 15000);

      const chunk: TemplateChunk = requireObject(response);
      const expectedOffset = index * metadata.chunk_size;
      if (chunk.transfer_id !== transferId ||
          chunk.chunk_index !== index ||
          chunk.offset !== expectedOffset ||
          chunk.chunk_length !== metadata.chunk_size) {
        throw new Error("Metadata chunk " + index + " tidak valid.");
      }

      const decoded = decodeBase64Strict(chunk.chunk_base64);
      if (decoded.length !== metadata.chunk_size ||
          expectedOffset + decoded.length > assembled.length) {
        decoded.fill(0);
        throw new Error("Ukuran chunk " + index + " tidak valid.");
      }
      assembled.set(decoded, expectedOffset);
      decoded.fill(0);
    }

    const actualCrc = crc32(assembled);
    const expectedCrc = Number(metadata.crc32) >>> 0;
    if (assembled.length !== 1536 || actualCrc !== expectedCrc) {
      throw new Error("CRC32 atau panjang template tidak cocok.");
    }

    // Copy into a fresh ArrayBuffer-backed view for the Web Crypto BufferSource type.
    const digestInput = new Uint8Array(assembled.length);
    digestInput.set(assembled);
    const digest = await crypto.subtle.digest("SHA-256", digestInput.buffer);
    digestInput.fill(0);
    const sha256Hex = Array.from(new Uint8Array(digest))
      .map((byte) => byte.toString(16).padStart(2, "0"))
      .join("")
      .toUpperCase();

    completed = true;
    const bytes = assembled;
    assembled = null;
    return {
      metadata,
      bytes,
      crc32Hex: "0x" + actualCrc.toString(16).padStart(8, "0").toUpperCase(),
      sha256Hex
    };
  } finally {
    if (assembled) assembled.fill(0);
    if (transferId !== null && client.isConnected) {
      try {
        await client.sendCommand("END_TEMPLATE_EXPORT", { transfer_id: transferId }, 5000);
      } catch {
        // Firmware also clears the transfer cache on timeout or USB session loss.
      }
    }
    if (!completed) {
      // No biometric buffer is retained when any validation step fails.
    }
  }
}
