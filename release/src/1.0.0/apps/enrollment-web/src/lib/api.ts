export interface CreateEnrollmentInput {
  operator: {
    id?: string;
    name: string;
    sim_valid_until: string;
  };
  finger_position: "RIGHT_THUMB" | "LEFT_THUMB";
  source: {
    device_id: string | null;
    slot: number;
  };
  template: {
    encoding: "base64";
    format: string;
    length: number;
    crc32: string;
    sha256: string;
    data: string;
  };
}

export interface CreateEnrollmentResult {
  request_id: string;
  operator: {
    id: string;
    name: string;
    sim_valid_until: string;
    status: string;
    enrollment_status: "incomplete" | "complete";
    fingerprint_count: number;
  };
  template: {
    id: string;
    finger_position: "RIGHT_THUMB" | "LEFT_THUMB";
    sensor_model: string;
    format: string;
    length: number;
    crc32: string;
    sha256: string;
    source_device_id: string | null;
    source_slot: number;
  };
}

interface ApiEnvelope<T> {
  data?: T;
  error?: {
    code?: string;
    message?: string;
  };
}

const API_BASE_URL = (import.meta.env.VITE_API_BASE_URL ?? "http://127.0.0.1:3001")
  .replace(/\/$/, "");

export function encodeTemplateBase64(bytes: Uint8Array): string {
  let binary = "";
  for (let offset = 0; offset < bytes.length; offset += 0x8000) {
    binary += String.fromCharCode(...bytes.subarray(offset, Math.min(offset + 0x8000, bytes.length)));
  }
  return btoa(binary);
}

async function request<T>(path: string, init?: RequestInit): Promise<T> {
  let response: Response;
  try {
    response = await fetch(API_BASE_URL + path, {
      ...init,
      headers: {
        Accept: "application/json",
        ...(init?.body ? { "Content-Type": "application/json" } : {}),
        ...init?.headers
      }
    });
  } catch {
    throw new Error("Tidak dapat menghubungi API enrollment. Pastikan backend berjalan di " + API_BASE_URL + ".");
  }

  let payload: ApiEnvelope<T>;
  try {
    payload = await response.json() as ApiEnvelope<T>;
  } catch {
    throw new Error("API mengirim respons yang tidak dapat dibaca.");
  }

  if (!response.ok || !payload.data) {
    throw new Error(payload.error?.message ?? ("API request gagal dengan HTTP " + response.status + "."));
  }
  return payload.data;
}

export function createEnrollment(input: CreateEnrollmentInput): Promise<CreateEnrollmentResult> {
  return request<CreateEnrollmentResult>("/api/v1/enrollments", {
    method: "POST",
    body: JSON.stringify(input)
  });
}

export interface BatchEnrollmentInput {
  request_id: string;
  operator: {
    name: string;
    sim_valid_until: string;
  };
  templates: Array<{
    finger_position: "RIGHT_THUMB" | "LEFT_THUMB";
    source: {
      device_id: string | null;
      slot: number;
    };
    template: {
      encoding: "base64";
      format: string;
      length: number;
      crc32: string;
      sha256: string;
      data: string;
    };
  }>;
}

export interface BatchEnrollmentResult {
  request_id: string;
  operator: {
    id: string;
    name: string;
    sim_valid_until: string;
    status: string;
    enrollment_status: "complete";
    fingerprint_count: number;
  };
  templates: Array<{
    id: string;
    finger_position: "RIGHT_THUMB" | "LEFT_THUMB";
    sensor_model: string;
    format: string;
    length: number;
    crc32: string;
    sha256: string;
    source_device_id: string | null;
    source_slot: number;
  }>;
  idempotent_replay: boolean;
}

export function createBatchEnrollment(input: BatchEnrollmentInput): Promise<BatchEnrollmentResult> {
  return request<BatchEnrollmentResult>("/api/v1/enrollments/batch", {
    method: "POST",
    body: JSON.stringify(input)
  });
}

export function getBatchEnrollment(requestId: string): Promise<BatchEnrollmentResult> {
  return request<BatchEnrollmentResult>("/api/v1/enrollments/batch/" + encodeURIComponent(requestId));
}
