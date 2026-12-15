import { useCallback, useEffect, useRef, useState } from "react";
import { EnrollmentSerialClient, type DeviceIdentity, type ProtocolEvent } from "./lib/protocol";
import { exportStoredTemplate, type VerifiedTemplate } from "./lib/templateExport";
import { createBatchEnrollment, encodeTemplateBase64, type BatchEnrollmentResult } from "./lib/api";

type SlotState = { slot: number; occupied: boolean };
type LogEntry = { id: number; time: string; message: string };

export default function App() {
  const clientRef = useRef<EnrollmentSerialClient | null>(null);
  const templateRef = useRef<Partial<Record<"RIGHT_THUMB" | "LEFT_THUMB", VerifiedTemplate>>>({});
  const requestIdRef = useRef<string | null>(null);
  const logSequence = useRef(0);

  const [connected, setConnected] = useState(false);
  const [sessionReady, setSessionReady] = useState(false);
  const [busy, setBusy] = useState(false);
  const [device, setDevice] = useState<DeviceIdentity | null>(null);
  const [templateCount, setTemplateCount] = useState<number | null>(null);
  const [slots, setSlots] = useState<SlotState[]>([]);
  const [nextSlot, setNextSlot] = useState<number | null>(null);
  const [selectedSlot, setSelectedSlot] = useState("1");
  const [operatorName, setOperatorName] = useState("");
  const [simValidUntil, setSimValidUntil] = useState("");
  const [operatorId, setOperatorId] = useState<string | null>(null);
  const [fingerPosition, setFingerPosition] = useState<"RIGHT_THUMB" | "LEFT_THUMB">("RIGHT_THUMB");
  const [verified, setVerified] = useState<Partial<Record<"RIGHT_THUMB" | "LEFT_THUMB", Omit<VerifiedTemplate, "bytes">>>>({});
  const [savedEnrollment, setSavedEnrollment] = useState<BatchEnrollmentResult | null>(null);
  const [temporarySlots, setTemporarySlots] = useState<number[]>([]);
  const [enrollmentStarted, setEnrollmentStarted] = useState(false);
  const [successCooldown, setSuccessCooldown] = useState(false);
  const [preparedSlot, setPreparedSlot] = useState<number | null>(null);
  const [captureComplete, setCaptureComplete] = useState(false);
  const [temporaryRecoveryPending, setTemporaryRecoveryPending] = useState(false);
  const [notice, setNotice] = useState("Hubungkan Enrollment Device melalui USB untuk memulai.");
  const [noticeKind, setNoticeKind] = useState<"info" | "success" | "error">("info");
  const [logs, setLogs] = useState<LogEntry[]>([]);

  const appendLog = useCallback((message: string) => {
    const entry = {
      id: ++logSequence.current,
      time: new Date().toLocaleTimeString("id-ID"),
      message
    };
    setLogs((current) => [...current.slice(-79), entry]);
  }, []);

  const clearTemplate = useCallback((preserveDatabaseConfirmation = false) => {
    for (const template of Object.values(templateRef.current)) template?.bytes.fill(0);
    templateRef.current = {};
    setVerified({});
    if (!preserveDatabaseConfirmation) setSavedEnrollment(null);
  }, []);

  const onDeviceEvent = useCallback((event: ProtocolEvent) => {
    if (event.event === "DEVICE_READY") setNotice("Perangkat siap.");
  }, []);

  const refreshDevice = useCallback(async (client: EnrollmentSerialClient) => {
    const info = await client.sendCommand<DeviceIdentity>("GET_INFO");
    setDevice(info.data);

    const count = await client.sendCommand<{ template_count: number }>("GET_TEMPLATE_COUNT");
    setTemplateCount(count.data.template_count);

    const next = await client.sendCommand<{ available: boolean; slot: number | null }>(
      "GET_NEXT_AVAILABLE_SLOT"
    );
    setNextSlot(next.data.available ? next.data.slot : null);

    const pending = await client.sendCommand<{ pending: boolean; prepared: boolean; slot: number; slots?: number[] }>("GET_TEMPORARY_STATE");
    const recoveredSlots = pending.data.slots ?? (pending.data.pending && pending.data.slot >= 3 ? [pending.data.slot] : []);
    setTemporarySlots(recoveredSlots);
    setTemporaryRecoveryPending(recoveredSlots.length > 0);
    if (pending.data.prepared && pending.data.slot >= 3) {
      setPreparedSlot(pending.data.slot);
      setEnrollmentStarted(true);
      setCaptureComplete(false);
      setFingerPosition(recoveredSlots.length > 0 ? "LEFT_THUMB" : "RIGHT_THUMB");
    }

    const slotResults: SlotState[] = [];
    for (const slot of [1, 2, 3]) {
      const response = await client.sendCommand<{ slot: number; occupied: boolean }>(
        "GET_TEMPLATE_INFO",
        { slot }
      );
      slotResults.push({ slot: response.data.slot, occupied: response.data.occupied });
    }
    setSlots(slotResults);
    if (slotResults.some((item) => item.slot === Number(selectedSlot) && item.occupied)) {
      // Keep the user's selected occupied slot.
    } else {
      const firstOccupied = slotResults.find((item) => item.occupied);
      if (firstOccupied) setSelectedSlot(String(firstOccupied.slot));
    }
  }, [selectedSlot]);

  const disconnect = useCallback(async () => {
    // Keep only the database-confirmed cleanup marker; clear biometric bytes.
    clearTemplate(Boolean(savedEnrollment));
    setSessionReady(false);
    setConnected(false);
    setDevice(null);
    setTemplateCount(null);
    setSlots([]);
    setNextSlot(null);
    const client = clientRef.current;
    clientRef.current = null;
    if (client) await client.disconnect();
    setNotice("Perangkat terputus. Buffer biometrik di memori browser telah dibersihkan.");
    setNoticeKind("info");
  }, [clearTemplate, savedEnrollment]);

  const connect = async () => {
    if (busy) return;
    setBusy(true);
    setNotice("Meminta izin akses USB...");
    setNoticeKind("info");
    try {
      const client = new EnrollmentSerialClient(appendLog, onDeviceEvent);
      clientRef.current = client;
      const identity = await client.connect();
      setDevice(identity);
      setConnected(true);
      setSessionReady(true);
      await refreshDevice(client);
      setNotice("Handshake berhasil. Perangkat siap digunakan.");
      setNoticeKind("success");
    } catch (error) {
      appendLog("CONNECT ERROR · " + (error instanceof Error ? error.message : "unknown"));
      const client = clientRef.current;
      clientRef.current = null;
      if (client) await client.disconnect();
      setConnected(false);
      setSessionReady(false);
      setNotice(error instanceof Error ? error.message : "Gagal menghubungkan perangkat.");
      setNoticeKind("error");
    } finally {
      setBusy(false);
    }
  };

  const refresh = async () => {
    const client = clientRef.current;
    if (!client || busy) return;
    setBusy(true);
    try {
      await refreshDevice(client);
      setNotice("Status perangkat berhasil diperbarui.");
      setNoticeKind("success");
    } catch (error) {
      setNotice(error instanceof Error ? error.message : "Gagal membaca status perangkat.");
      setNoticeKind("error");
      appendLog("REFRESH FAILED · " + (error instanceof Error ? error.message : "unknown"));
    } finally {
      setBusy(false);
    }
  };

  const startEnrollment = async () => {
    const client = clientRef.current;
    if (!client || !sessionReady || busy || enrollmentStarted) return;
    setBusy(true);
    setNotice("Starting enrollment session...");
    setNoticeKind("info");
    try {
      const response = await client.sendCommand<{ prepared: boolean; slot: number; persistent: boolean }>("ENROLL_PREPARE");
      if (!response.data.prepared || response.data.persistent !== false || response.data.slot < 3) {
        throw new Error("Perangkat tidak memberikan slot temporary yang aman.");
      }
      clearTemplate();
      requestIdRef.current = crypto.randomUUID();
      setTemporarySlots([]);
      setFingerPosition("RIGHT_THUMB");
      setPreparedSlot(response.data.slot);
      setTemporaryRecoveryPending(false);
      setSelectedSlot(String(response.data.slot));
      setEnrollmentStarted(true);
      setCaptureComplete(false);
      setNotice("Enrollment dimulai. Siapkan jempol kanan terlebih dahulu.");
      setNoticeKind("success");
      appendLog("ENROLLMENT STARTED · temporary slot " + response.data.slot);
    } catch (error) {
      setNotice(error instanceof Error ? error.message : "Gagal memulai enrollment.");
      setNoticeKind("error");
      appendLog("ENROLLMENT START FAILED · " + (error instanceof Error ? error.message : "unknown"));
    } finally {
      setBusy(false);
    }
  };

  const waitForFingerState = async (client: EnrollmentSerialClient, expected: boolean) => {
    const deadline = Date.now() + 60000;
    while (Date.now() < deadline) {
      const status = await client.sendCommand<{ finger_present: boolean | null }>("GET_STATUS", {}, 5000);
      if (status.data.finger_present === expected) return;
      await new Promise((resolve) => window.setTimeout(resolve, 180));
    }
    throw new Error(expected
      ? "Waktu habis menunggu jari menyentuh sensor."
      : "Waktu habis menunggu jari diangkat dari sensor.");
  };

  const handleFingerprintMismatch = async (client: EnrollmentSerialClient) => {
    appendLog("FINGERPRINT MISMATCH · R503 reported that the two captures do not match");
    setNotice("Fingerprint " + fingerPosition.replace("_", " ").toLowerCase() + " tidak cocok. Silakan ulangi jari yang sama.");
    setNoticeKind("error");

    // The protocol client rejects every response whose status is "error".
    // Wait for the firmware's 3-second OLED/LED failure sequence to finish.
    await new Promise((resolve) => window.setTimeout(resolve, 3200));

    // The firmware has already reset the volatile preparation state because
    // createModel() failed before any temporary template was stored.
    try {
      await refreshDevice(client);
    } catch (error) {
      appendLog("POST-MISMATCH STATUS REFRESH WARNING · " +
        (error instanceof Error ? error.message : "unknown"));
    }

    clearTemplate();
    setEnrollmentStarted(false);
    setPreparedSlot(null);
    setCaptureComplete(false);
    setTemporaryRecoveryPending(false);
    setNotice("Fingerprint tidak cocok. Tahap " + fingerPosition.replace("_", " ").toLowerCase() + " direset. Silakan mulai ulang tahap ini.");
    setNoticeKind("error");
    appendLog("ENROLLMENT AUTO-CANCELLED · dashboard and device preparation state reset");
  };

  const runGuidedCapture = async () => {
    const client = clientRef.current;
    if (!client || !enrollmentStarted || !preparedSlot || busy || captureComplete) return;
    if (!operatorName.trim() || !simValidUntil) {
      setNotice("Isi nama operator dan tanggal berlaku SIM sebelum fingerprint capture.");
      setNoticeKind("error");
      return;
    }

    clearTemplate();
    setBusy(true);
    const thumbLabel = fingerPosition === "RIGHT_THUMB" ? "right" : "left";
    setNotice("Place your " + thumbLabel + " thumb on the sensor.");
    setNoticeKind("info");
    try {
      const firstPrompt = await client.sendCommand("ENROLL_UI_STATE", { state: "prompt_first", finger_position: fingerPosition });
      if (firstPrompt.status !== "ok") throw new Error("Could not show first fingerprint prompt.");
      await waitForFingerState(client, true);
      const firstCapture = await client.sendCommand("ENROLL_CAPTURE_FIRST");
      if (firstCapture.status !== "ok") throw new Error("First fingerprint capture failed: " + String((firstCapture.data as Record<string, unknown>).code ?? "sensor error"));
      setNotice("Lift your " + thumbLabel + " thumb from the sensor.");
      const liftPrompt = await client.sendCommand("ENROLL_UI_STATE", { state: "lift_first", finger_position: fingerPosition });
      if (liftPrompt.status !== "ok") throw new Error("Could not show finger-removal prompt.");
      await waitForFingerState(client, false);

      setNotice("Place your " + thumbLabel + " thumb again on the sensor.");
      const secondPrompt = await client.sendCommand("ENROLL_UI_STATE", { state: "prompt_second", finger_position: fingerPosition });
      if (secondPrompt.status !== "ok") throw new Error("Could not show second fingerprint prompt.");
      await waitForFingerState(client, true);
      const secondCapture = await client.sendCommand("ENROLL_CAPTURE_SECOND");
      if (secondCapture.status !== "ok") throw new Error("Second fingerprint capture failed: " + String((secondCapture.data as Record<string, unknown>).code ?? "sensor error"));
      setNotice("Remove your finger from the sensor.");
      const removeSecondPrompt = await client.sendCommand("ENROLL_UI_STATE", { state: "remove_second", finger_position: fingerPosition });
      if (removeSecondPrompt.status !== "ok") throw new Error("Could not show second finger-removal prompt.");
      await waitForFingerState(client, false);

      const commit = await client.sendCommand<{ stored?: boolean; slot?: number; temporary?: boolean; code?: string; sensor_code?: number }>("ENROLL_COMMIT");
      if (!commit.data.stored || !commit.data.temporary || commit.data.slot !== preparedSlot) {
        throw new Error("Temporary fingerprint template was not committed safely.");
      }
      setCaptureComplete(true);
      setTemporaryRecoveryPending(true);

      setNotice("Fingerprint matched. Verifying template transfer...");
      const result = await exportStoredTemplate(client, preparedSlot);
      templateRef.current = result;
      setVerified({
        metadata: result.metadata,
        crc32Hex: result.crc32Hex,
        sha256Hex: result.sha256Hex
      });
      setCaptureComplete(true);
      setNotice("Fingerprint captured and matched. Save to database to complete enrollment.");
      setNoticeKind("success");
      appendLog("CAPTURE + MATCH PASS · temporary slot " + preparedSlot + " · CRC32 " + result.crc32Hex);
    } catch (error) {
      const message = error instanceof Error ? error.message : "Fingerprint capture failed.";
      if (message.includes("FINGERPRINTS_DO_NOT_MATCH")) {
        await handleFingerprintMismatch(client);
        return;
      }
      setNotice(message);
      setNoticeKind("error");
      appendLog("GUIDED CAPTURE FAILED · " + message);
    } finally {
      setBusy(false);
    }
  };

  const recoverTemporaryTemplate = async () => {
    const client = clientRef.current;
    if (!client || !preparedSlot || busy || verified || savedEnrollment) return;
    setBusy(true);
    setNotice("Recovering the temporary sensor template...");
    setNoticeKind("info");
    try {
      const result = await exportStoredTemplate(client, preparedSlot);
      templateRef.current = result;
      setVerified({
        metadata: result.metadata,
        crc32Hex: result.crc32Hex,
        sha256Hex: result.sha256Hex
      });
      setCaptureComplete(true);
      setTemporaryRecoveryPending(true);
      setNotice("Temporary template recovered and integrity verified. Save to database to finish.");
      setNoticeKind("success");
      appendLog("TEMPORARY TEMPLATE RECOVERY PASS · slot " + preparedSlot);
    } catch (error) {
      setNotice(error instanceof Error ? error.message : "Could not recover temporary template.");
      setNoticeKind("error");
      appendLog("TEMPORARY TEMPLATE RECOVERY FAILED · " + (error instanceof Error ? error.message : "unknown"));
    } finally {
      setBusy(false);
    }
  };

  const cleanupTemporaryTemplate = async (slot: number) => {
    const client = clientRef.current;
    if (!client) throw new Error("USB device is disconnected; reconnect before sensor cleanup.");
    const cleanup = await client.sendCommand<{ deleted: boolean; verified_empty: boolean; slot: number }>(
      "ENROLL_DELETE_TEMPORARY", { slot }, 10000
    );
    if (!cleanup.data.deleted || !cleanup.data.verified_empty || cleanup.data.slot !== slot) {
      throw new Error("Database saved, but temporary sensor-template deletion was not verified.");
    }

    const isFinalFinger = fingerPosition === "LEFT_THUMB";
    const screenState = isFinalFinger ? "success" : "ready";
    const successScreen = await client.sendCommand("ENROLL_UI_STATE", { state: screenState });
    if (successScreen.status !== "ok") {
      appendLog((isFinalFinger ? "OLED SUCCESS" : "OLED READY") + " SCREEN WARNING · sensor cleanup is verified");
    }

    if (templateRef.current) templateRef.current.bytes.fill(0);
    templateRef.current = null;
    setVerified(null);
    setCaptureComplete(false);
    setTemporaryRecoveryPending(false);
    setEnrollmentStarted(false);
    setPreparedSlot(null);
    setSavedEnrollment(null);
    appendLog("SENSOR CLEANUP PASS · " + fingerPosition + " · temporary slot " + slot + " verified empty");

    if (!isFinalFinger) {
      setFingerPosition("LEFT_THUMB");
      setSuccessCooldown(false);
      setNotice("Jempol kanan berhasil disimpan. Tekan Start Enrollment untuk merekam jempol kiri.");
      setNoticeKind("success");
    } else {
      setOperatorId(null);
      setOperatorName("");
      setSimValidUntil("");
      setFingerPosition("RIGHT_THUMB");
      setSuccessCooldown(true);
      setNotice("Enrollment completed. Kedua jempol berhasil didaftarkan.");
      setNoticeKind("success");
      window.setTimeout(() => {
        setSuccessCooldown(false);
        setNotice((current) => current === "Enrollment completed. Kedua jempol berhasil didaftarkan."
          ? "Device ready for next operator."
          : current);
      }, 5000);
    }

    try {
      await refreshDevice(client);
    } catch (error) {
      appendLog("POST-CLEANUP STATUS REFRESH WARNING · " + (error instanceof Error ? error.message : "unknown"));
    }
  };
  const cancelEnrollment = async () => {
    const client = clientRef.current;
    if (!client || !sessionReady || busy || !enrollmentStarted || savedEnrollment) return;
    const confirmed = window.confirm(
      "Cancel enrollment? Temporary fingerprint data in the R503 will be deleted and verified empty. If a database save already completed in another browser session, its database record will remain."
    );
    if (!confirmed) return;

    setBusy(true);
    setNotice("Cancelling enrollment and cleaning temporary sensor data...");
    setNoticeKind("info");
    try {
      if (temporaryRecoveryPending && preparedSlot !== null) {
        const cleanup = await client.sendCommand<{ deleted: boolean; verified_empty: boolean; slot: number }>(
          "ENROLL_DELETE_TEMPORARY", { slot: preparedSlot }, 10000
        );
        if (!cleanup.data.deleted || !cleanup.data.verified_empty || cleanup.data.slot !== preparedSlot) {
          throw new Error("Cancel incomplete: temporary sensor slot could not be verified empty.");
        }
        appendLog("CANCEL CLEANUP PASS · temporary slot " + preparedSlot + " verified empty");
      } else {
        await client.sendCommand("ENROLL_CANCEL");
      }

      const readyScreen = await client.sendCommand("ENROLL_UI_STATE", { state: "ready" });
      if (readyScreen.status !== "ok") appendLog("OLED READY SCREEN WARNING · cancellation completed");
      clearTemplate();
      setEnrollmentStarted(false);
      setPreparedSlot(null);
      setCaptureComplete(false);
      setTemporaryRecoveryPending(false);
      if (!operatorId) {
        setOperatorName("");
        setSimValidUntil("");
        setFingerPosition("RIGHT_THUMB");
      }
      setNotice(operatorId
        ? "Tahap jempol kiri dibatalkan. Data jempol kanan tetap tersimpan; enrollment dapat dilanjutkan."
        : "Enrollment cancelled. Temporary sensor data is cleared.");
      setNoticeKind("success");
      appendLog("ENROLLMENT CANCELLED");
      await refreshDevice(client);
    } catch (error) {
      setNotice(error instanceof Error ? error.message : "Enrollment cancellation failed.");
      setNoticeKind("error");
      appendLog("ENROLLMENT CANCEL FAILED · " + (error instanceof Error ? error.message : "unknown"));
    } finally {
      setBusy(false);
    }
  };

  const saveEnrollment = async () => {
    if (busy) return;
    // If SQL already confirmed persistence, never POST the same enrollment again.
    if (savedEnrollment) {
      const cleanupSlot = preparedSlot ?? templateRef.current?.metadata.slot;
      if (!cleanupSlot) {
        setNotice("Database saved, but the temporary slot reference is unavailable. Do not start another enrollment until this is reconciled.");
        setNoticeKind("error");
        return;
      }
      setBusy(true);
      setNotice("Database already confirmed. Verifying sensor cleanup...");
      setNoticeKind("info");
      try {
        await cleanupTemporaryTemplate(cleanupSlot);
      } catch (error) {
        setNotice(error instanceof Error ? error.message : "Sensor cleanup is still pending.");
        setNoticeKind("error");
        appendLog("SENSOR CLEANUP PENDING · " + (error instanceof Error ? error.message : "unknown"));
      } finally {
        setBusy(false);
      }
      return;
    }

    const template = templateRef.current;
    if (!template || !verified) return;
    const slot = template.metadata.slot;
    if (!operatorName.trim() || !simValidUntil) {
      setNotice("Isi nama operator dan tanggal berlaku SIM sebelum menyimpan.");
      setNoticeKind("error");
      return;
    }

    setBusy(true);
    setNotice("Verifying and saving template to database...");
    setNoticeKind("info");
    let templateBase64: string | null = null;
    let databaseConfirmed = false;
    try {
      templateBase64 = encodeTemplateBase64(template.bytes);
      const result = await createEnrollment({
        operator: { ...(operatorId ? { id: operatorId } : {}), name: operatorName.trim(), sim_valid_until: simValidUntil },
        finger_position: fingerPosition,
        source: { device_id: device?.device_id ?? null, slot },
        template: {
          encoding: "base64",
          format: template.metadata.template_format,
          length: template.bytes.length,
          crc32: template.crc32Hex,
          sha256: template.sha256Hex,
          data: templateBase64
        }
      });
      setSavedEnrollment(result);
      setOperatorId(result.operator.id);
      databaseConfirmed = true;
      appendLog("DATABASE SAVE PASS · operator " + result.operator.id + " · " + result.template.finger_position + " · template " + result.template.id + " · slot " + slot);
      setNotice("Database saved. Cleaning temporary fingerprint from sensor...");
      setNoticeKind("info");
      await cleanupTemporaryTemplate(slot);
    } catch (error) {
      setNotice(error instanceof Error ? error.message : "Enrollment save or cleanup failed.");
      setNoticeKind("error");
      appendLog((databaseConfirmed ? "SENSOR CLEANUP FAILED · " : "DATABASE SAVE FAILED · ") +
        (error instanceof Error ? error.message : "unknown"));
    } finally {
      templateBase64 = null;
      setBusy(false);
    }
  };

  useEffect(() => {
    const serial = navigator.serial;
    if (!serial) return;
    const handleDisconnect = () => {
      appendLog("USB device disconnect event");
      void disconnect();
    };
    serial.addEventListener("disconnect", handleDisconnect);
    return () => serial.removeEventListener("disconnect", handleDisconnect);
  }, [appendLog, disconnect]);

  useEffect(() => () => {
    if (templateRef.current) templateRef.current.bytes.fill(0);
    void clientRef.current?.disconnect();
  }, []);

  const canStartEnrollment = connected && sessionReady && !busy && !enrollmentStarted && !successCooldown;
  const canCapture = connected && sessionReady && enrollmentStarted && !busy &&
    Boolean(operatorName.trim()) && Boolean(simValidUntil) && !captureComplete;
  const canSaveEnrollment = Boolean((templateRef.current && verified) || savedEnrollment) && !busy;

  return (
    <main className="app-shell">
      <header className="topbar">
        <div className="brand">
          <div className="brand-mark">A</div>
          <div>
            <div className="brand-name">A.T.O.M.</div>
            <div className="brand-subtitle">ACCESS TRACKING AND OPERATIONAL MONITORING</div>
          </div>
        </div>
        <div className={"connection-pill " + (sessionReady ? "is-online" : "is-offline")}>
          <span className="status-dot" />
          {sessionReady ? "DEVICE ONLINE" : "DEVICE OFFLINE"}
        </div>
      </header>

      <section className="page-heading">
        <div>
          <div className="eyebrow">ENROLLMENT DEVICE · VERSION 1.0.0</div>
          <h1>Biometric enrollment</h1>
          <p>Guided two-thumb enrollment with independent template verification and temporary sensor cleanup.</p>
        </div>
        <div className="protocol-tag">USB CDC <span>115200 BAUD</span></div>
      </section>

      <section className="notice-row" data-kind={noticeKind}>
        <span className="notice-indicator" />
        <span>{notice}</span>
      </section>

      <div className="main-grid">
        <section className="panel connection-panel">
          <div className="panel-heading">
            <div>
              <div className="eyebrow">01 / DEVICE</div>
              <h2>Device connection</h2>
            </div>
            <span className={"mini-status " + (sessionReady ? "good" : "muted-status")}>
              {sessionReady ? "CONNECTED" : "NOT CONNECTED"}
            </span>
          </div>
          <div className="device-identity">
            <div className="device-icon">USB</div>
            <div className="device-copy">
              <strong>{device?.device_type ?? "ATOMIC_ENROLLMENT_DEVICE"}</strong>
              <span>{device ? device.hardware + " · Firmware " + device.firmware_version : "ESP32-C3 · R503"}</span>
            </div>
          </div>
          <div className="button-row">
            {!connected ? (
              <button className="button primary" onClick={connect} disabled={busy}>
                {busy ? "Connecting..." : "Connect USB device"}
              </button>
            ) : (
              <>
                <button className="button secondary" onClick={() => void refresh()} disabled={busy}>
                  Refresh status
                </button>
                <button className="button danger" onClick={() => void disconnect()} disabled={busy}>
                  Disconnect
                </button>
              </>
            )}
          </div>
          <div className="device-meta">
            <div><span>Protocol</span><strong>{device?.protocol_version ?? "—"}</strong></div>
            <div><span>Device ID</span><strong>{device?.device_id ?? "Not provisioned"}</strong></div>
            <div><span>Device state</span><strong>{device?.state ?? "—"}</strong></div>
          </div>
        </section>

        <section className="panel database-panel">
          <div className="panel-heading">
            <div>
              <div className="eyebrow">02 / SENSOR</div>
              <h2>Fingerprint database</h2>
            </div>
            <span className="read-only-tag">READ ONLY</span>
          </div>
          <div className="metric">
            <div className="metric-number">{templateCount === null ? "—" : templateCount}</div>
            <div><strong>Stored templates</strong><span>R503 internal library</span></div>
          </div>
          <div className="slot-list">
            {slots.map((item) => (
              <div className="slot-row" key={item.slot}>
                <span>Slot {String(item.slot).padStart(2, "0")}</span>
                <span className={item.occupied ? "slot-occupied" : "slot-empty"}>
                  <i />{item.occupied ? "Occupied" : "Empty"}
                </span>
              </div>
            ))}
            {!connected && <div className="empty-hint">Connect perangkat untuk membaca status slot.</div>}
          </div>
          <div className="next-slot">Next available slot <strong>{nextSlot ?? "—"}</strong></div>
        </section>

        <section className="panel export-panel">
          <div className="panel-heading">
            <div>
              <div className="eyebrow">03 / ENROLLMENT</div>
              <h2>Two-finger enrollment</h2>
            </div>
            <span className={enrollmentStarted ? "mini-status good" : "optional-tag"}>
              {enrollmentStarted ? "SESSION READY" : "NOT STARTED"}
            </span>
          </div>
          <p className="panel-description">Daftarkan kedua jempol secara berurutan. Keduanya memiliki hak autentikasi yang sama dan terhubung ke satu operator. Setiap template disimpan terpisah lalu temporary slot R503 dibersihkan dan diverifikasi kosong.</p>
          <div className="integrity-grid">
            <div><span>Finger step</span><strong>{fingerPosition === "RIGHT_THUMB" ? "1 / 2 · RIGHT" : "2 / 2 · LEFT"}</strong></div>
            <div><span>Operator record</span><strong>{operatorId ? "ID " + operatorId : "New operator"}</strong></div>
            <div><span>Enrollment</span><strong>{savedEnrollment?.operator.enrollment_status === "complete" ? "DB COMPLETE · CLEANUP" : operatorId ? "PARTIAL · 1 / 2" : "NOT SAVED"}</strong></div>
          </div>
          <div className="button-row">
            <button className="button primary" onClick={() => void startEnrollment()} disabled={!canStartEnrollment}>
              Start Enrollment
            </button>
            <button className="button primary export-button" onClick={() => void runGuidedCapture()} disabled={!canCapture}>
              Capture {fingerPosition === "RIGHT_THUMB" ? "Right Thumb" : "Left Thumb"}
            </button>
            {enrollmentStarted && !savedEnrollment && (
              <button className="button danger" onClick={() => void cancelEnrollment()} disabled={busy}>
                Cancel Enrollment
              </button>
            )}
          </div>
          {enrollmentStarted && captureComplete && !verified && !savedEnrollment && (
            <button className="button secondary" onClick={() => void recoverTemporaryTemplate()} disabled={!connected || busy || !preparedSlot}>
              {busy ? "Recovering..." : "Recover temporary template"}
            </button>
          )}
          <div className="integrity-grid">
            <div><span>Temporary slot</span><strong>{preparedSlot ?? "—"}</strong></div>
            <div><span>Template size</span><strong>1536 <small>bytes</small></strong></div>
            <div><span>Capture</span><strong>{captureComplete ? "MATCHED" : fingerPosition + " · 2 CAPTURES"}</strong></div>
          </div>
          {(verified || savedEnrollment) && (
            <div className="verification-result">
              {verified && <>
                <div className="verification-title"><span className="check-icon">✓</span> Integrity verified</div>
                <div className="hash-row"><span>CRC32</span><code>{verified.crc32Hex}</code></div>
                <div className="hash-row"><span>SHA-256</span><code>{verified.sha256Hex}</code></div>
              </>}
              {savedEnrollment ? (
                <>
                  <div className="metadata-note">Database confirmed · Operator ID {savedEnrollment.operator.id} · Template ID {savedEnrollment.template.id}</div>
                  <button className="button primary" onClick={() => void saveEnrollment()} disabled={busy || !connected}>
                    {busy ? "Cleaning sensor..." : "Retry sensor cleanup"}
                  </button>
                </>
              ) : (
                <button className="button primary" onClick={() => void saveEnrollment()} disabled={!canSaveEnrollment}>
                  {busy ? "Saving..." : "Save enrollment to database"}
                </button>
              )}
            </div>
          )}
        </section>

        <section className="panel operator-panel">
          <div className="panel-heading">
            <div>
              <div className="eyebrow">04 / OPERATOR METADATA</div>
              <h2>Operator information</h2>
            </div>
            <span className="optional-tag">LOCAL FORM</span>
          </div>
          <p className="panel-description">Isi metadata saat enrollment jempol kanan. Setelah jempol kanan tersimpan, metadata dikunci dan digunakan kembali untuk pendaftaran jempol kiri pada operator yang sama.</p>
          <div className="form-grid">
            <label className="full-field">
              <span>Operator name</span>
              <input value={operatorName} onChange={(event) => setOperatorName(event.target.value)} placeholder="Masukkan nama operator" maxLength={120} disabled={!enrollmentStarted || busy || Boolean(operatorId)} />
            </label>
            <label className="full-field">
              <span>SIM valid until</span>
              <input type="date" value={simValidUntil} onChange={(event) => setSimValidUntil(event.target.value)} disabled={!enrollmentStarted || busy || Boolean(operatorId)} />
            </label>
          </div>
          <div className="metadata-note">Setiap jari harus melewati dua capture yang cocok. Status operator baru menjadi COMPLETE setelah RIGHT_THUMB dan LEFT_THUMB tersimpan dan lolos verifikasi integritas.</div>
        </section>
      </div>

      <section className="panel log-panel">
        <div className="panel-heading">
          <div>
            <div className="eyebrow">DIAGNOSTICS</div>
            <h2>Protocol activity</h2>
          </div>
          <button className="text-button" onClick={() => setLogs([])}>Clear log</button>
        </div>
        <div className="log-list" aria-live="polite">
          {logs.length === 0 ? <div className="empty-hint">Belum ada aktivitas.</div> : logs.map((entry) => (
            <div className="log-entry" key={entry.id}>
              <time>{entry.time}</time><span>{entry.message}</span>
            </div>
          ))}
        </div>
        <div className="security-footnote">Biometric payload tidak ditampilkan di log. Buffer template hanya berada di RAM browser dan dibersihkan saat disconnect atau saat pengguna menekan Clear biometric buffer.</div>
      </section>

      <footer className="footer">
        <span>A.T.O.M. · Access Tracking and Operational Monitoring</span>
        <span>1.0.0 TUNING BUILD · PROTOCOL 1.0</span>
      </footer>
    </main>
  );
}