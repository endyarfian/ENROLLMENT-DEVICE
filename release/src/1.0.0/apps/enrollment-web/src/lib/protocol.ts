export const PROTOCOL_VERSION = "1.0";
export const USB_BAUD_RATE = 115200;

export interface DeviceIdentity {
  device_type?: string;
  device_id?: string | null;
  firmware_version?: string;
  protocol_version?: string;
  hardware?: string;
  state?: string;
}

export interface ProtocolResponse<T = Record<string, unknown>> {
  type: "response";
  protocol: string;
  id: string | null;
  status: "ok" | "error";
  data: T;
}

export interface ProtocolEvent {
  type: "event";
  protocol: string;
  event: string;
  data: Record<string, unknown>;
}

type PendingRequest = {
  resolve: (response: ProtocolResponse) => void;
  reject: (error: Error) => void;
  timer: number;
};

type LogHandler = (entry: string) => void;
type EventHandler = (event: ProtocolEvent) => void;

function redactResponse(response: ProtocolResponse): ProtocolResponse {
  const copy = structuredClone(response);
  const data = copy.data as Record<string, unknown>;
  for (const key of ["chunk_base64", "template_base64"]) {
    if (typeof data[key] === "string") data[key] = "[REDACTED: BIOMETRIC DATA]";
  }
  return copy;
}

export class EnrollmentSerialClient {
  private port: SerialPort | null = null;
  private reader: ReadableStreamDefaultReader<Uint8Array> | null = null;
  private writer: WritableStreamDefaultWriter<Uint8Array> | null = null;
  private pending = new Map<string, PendingRequest>();
  private buffer = "";
  private sequence = 0;
  private connected = false;
  private closing = false;

  constructor(
    private readonly onLog: LogHandler,
    private readonly onEvent: EventHandler
  ) {}

  get isConnected(): boolean {
    return this.connected;
  }

  async connect(): Promise<DeviceIdentity> {
    if (!navigator.serial) {
      throw new Error("Web Serial tidak tersedia. Gunakan Chrome/Edge desktop melalui localhost atau HTTPS.");
    }
    if (this.connected) throw new Error("Perangkat sudah terhubung.");

    this.port = await navigator.serial.requestPort();
    await this.port.open({ baudRate: USB_BAUD_RATE });
    if (!this.port.readable || !this.port.writable) {
      await this.port.close();
      this.port = null;
      throw new Error("USB serial stream tidak tersedia.");
    }

    this.reader = this.port.readable.getReader();
    this.writer = this.port.writable.getWriter();
    this.connected = true;
    this.closing = false;
    this.onLog("USB connected · 115200 baud");
    void this.readLoop();

    const hello = await this.sendCommand<DeviceIdentity>("HELLO", {}, 5000);
    if (hello.status !== "ok") {
      await this.disconnect();
      throw new Error(String((hello.data as Record<string, unknown>).code ?? "HELLO gagal"));
    }
    this.onLog("HANDSHAKE PASS · " + JSON.stringify(hello.data));
    return hello.data;
  }

  async sendCommand<T = Record<string, unknown>>(
    command: string,
    data: Record<string, unknown> = {},
    timeoutMs = 5000
  ): Promise<ProtocolResponse<T>> {
    if (!this.connected || !this.writer) throw new Error("Perangkat belum terhubung.");
    const id = "web-" + Date.now().toString(36) + "-" + (++this.sequence).toString(36);
    const request = {
      type: "command",
      protocol: PROTOCOL_VERSION,
      id,
      command,
      data
    };

    const responsePromise = new Promise<ProtocolResponse>((resolve, reject) => {
      const timer = window.setTimeout(() => {
        this.pending.delete(id);
        reject(new Error("Timeout menunggu respons " + command));
      }, timeoutMs);
      this.pending.set(id, { resolve, reject, timer });
    });

    try {
      await this.writer.write(new TextEncoder().encode(JSON.stringify(request) + "\n"));
      this.onLog("TX " + command);
    } catch (error) {
      const pending = this.pending.get(id);
      if (pending) {
        window.clearTimeout(pending.timer);
        this.pending.delete(id);
      }
      throw error instanceof Error ? error : new Error("Gagal mengirim perintah.");
    }

    const response = await responsePromise;
    if (response.status !== "ok") {
      const dataObject = response.data as Record<string, unknown>;
      throw new Error(String(dataObject.code ?? command + " gagal"));
    }
    return response as ProtocolResponse<T>;
  }

  async disconnect(): Promise<void> {
    if (this.closing) return;
    this.closing = true;
    this.connected = false;

    for (const [id, pending] of this.pending) {
      window.clearTimeout(pending.timer);
      pending.reject(new Error("USB terputus."));
      this.pending.delete(id);
    }

    try {
      await this.reader?.cancel();
    } catch {
      // The USB device may already have been removed.
    }
    try {
      this.reader?.releaseLock();
    } catch {
      // Reader may already be released by the read loop.
    }
    try {
      this.writer?.releaseLock();
    } catch {
      // Writer may already be released.
    }
    this.reader = null;
    this.writer = null;

    try {
      await this.port?.close();
    } catch {
      // Ignore close errors after physical disconnect.
    }
    this.port = null;
    this.buffer = "";
    this.onLog("USB disconnected");
    this.closing = false;
  }

  private async readLoop(): Promise<void> {
    const decoder = new TextDecoder();
    try {
      while (this.connected && this.reader) {
        const result = await this.reader.read();
        if (result.done) break;
        if (result.value) {
          this.buffer += decoder.decode(result.value, { stream: true });
          let newline = this.buffer.indexOf("\n");
          while (newline >= 0) {
            const line = this.buffer.slice(0, newline).replace(/\r$/, "");
            this.buffer = this.buffer.slice(newline + 1);
            this.handleLine(line);
            newline = this.buffer.indexOf("\n");
          }
          if (this.buffer.length > 4096) {
            this.buffer = "";
            this.onLog("RX rejected · line exceeded host safety limit");
          }
        }
      }
    } catch (error) {
      if (this.connected) {
        this.onLog("USB read error · " + (error instanceof Error ? error.message : "unknown"));
      }
    } finally {
      try {
        this.reader?.releaseLock();
      } catch {
        // Lock may have been released during disconnect.
      }
      this.reader = null;
      if (this.connected && !this.closing) {
        this.connected = false;
        for (const [id, pending] of this.pending) {
          window.clearTimeout(pending.timer);
          pending.reject(new Error("Koneksi USB terputus."));
          this.pending.delete(id);
        }
        this.onLog("USB stream closed");
      }
    }
  }

  private handleLine(line: string): void {
    if (!line.trim()) return;
    let message: ProtocolResponse | ProtocolEvent;
    try {
      message = JSON.parse(line) as ProtocolResponse | ProtocolEvent;
    } catch {
      // ESP32 ROM boot text is not part of the JSON Lines protocol.
      this.onLog("RX non-JSON ignored");
      return;
    }

    if (message.type === "event") {
      this.onEvent(message);
      this.onLog("EVENT " + message.event);
      return;
    }
    if (message.type !== "response") {
      this.onLog("RX unknown frame ignored");
      return;
    }

    const safe = redactResponse(message);
    this.onLog("RX " + message.status + " · " + JSON.stringify(safe.data));
    const waiter = message.id ? this.pending.get(message.id) : undefined;
    if (waiter && message.id) {
      window.clearTimeout(waiter.timer);
      this.pending.delete(message.id);
      waiter.resolve(message);
    }
  }
}