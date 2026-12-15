import { useCallback, useEffect, useRef, useState } from "react";
import { EnrollmentSerialClient, type DeviceIdentity, type ProtocolEvent } from "./lib/protocol";
import { exportStoredTemplate, type VerifiedTemplate } from "./lib/templateExport";
import { createBatchEnrollment, encodeTemplateBase64, getBatchEnrollment, type BatchEnrollmentResult } from "./lib/api";

type SlotState = { slot: number; occupied: boolean };
type LogEntry = { id: number; time: string; message: string };

export default function App() {
  const clientRef = useRef<EnrollmentSerialClient | null>(null);
  const templateRef = useRef<Partial<Record<"RIGHT_THUMB" | "LEFT_THUMB", VerifiedTemplate>>>({});
  const requestIdRef = useRef<string | null>(window.sessionStorage.getItem("atom_batch_request_id"));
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
  const [mismatchCleanupPending, setMismatchCleanupPending] = useState(false);
  const [successCooldown, setSuccessCooldown] = useState(false);
  const [preparedSlot, setPreparedSlot] = useState<number | null>(null);
  const [captureComplete, setCaptureComplete] = useState(false);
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
    if (recoveredSlots.length > 0) {
      setEnrollmentStarted(true);
      if (requestIdRef.current) {
        try {
          const committed = await getBatchEnrollment(requestIdRef.current);
          setSavedEnrollment(committed);
          setOperatorId(committed.operator.id);
        } catch {
          // A 404 means the batch has not committed; recover/capture can continue.
        }
      }
    }
    if (pending.data.prepared && pending.data.slot >= 3) {
      setPreparedSlot(pending.data.slot);
      setEnrollmentStarted(true);
      setCaptureComplete(false);
      setFingerPosition(recoveredSlots.length > 0 ? "LEFT_THUMB" : "RIGHT_THUMB");
    } else {
      setPreparedSlot(null);
      if (recoveredSlots.length > 0) setFingerPosition("LEFT_THUMB");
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
      window.sessionStorage.setItem("atom_batch_request_id", requestIdRef.current);
      setTemporarySlots([]);
      setFingerPosition("RIGHT_THUMB");
      setPreparedSlot(response.data.slot);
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
    const failedPosition = fingerPosition;
    appendLog("BATCH ENROLLMENT FAILED · FINGERPRINTS_DO_NOT_MATCH · " + failedPosition);
    setNotice("ENROLLMENT FAILED — kedua capture tidak cocok. Membatalkan seluruh sesi dan membersihkan semua temporary template...");
    setNoticeKind("error");

    // Let the device's failure screen remain visible briefly before returning it to ready.
    await new Promise((resolve) => window.setTimeout(resolve, 3200));

    try {
      await client.sendCommand("ENROLL_CANCEL");
      const slotsToDelete = [...new Set([
        ...temporarySlots,
        ...Object.values(templateRef.current).map((template) => template?.metadata.slot ?? 0),
        preparedSlot ?? 0
      ])].filter((slot) => slot >= 3).sort((a, b) => b - a);

      for (const slot of slotsToDelete) {
        const cleanup = await client.sendCommand<{ deleted: boolean; verified_empty: boolean; slot: number }>(
          "ENROLL_DELETE_TEMPORARY", { slot }, 10000
        );
        if (!cleanup.data.deleted || !cleanup.data.verified_empty || cleanup.data.slot !== slot) {
          throw new Error("Temporary slot " + slot + " belum dapat diverifikasi kosong.");
        }
        appendLog("MISMATCH CLEANUP PASS · temporary slot " + slot + " verified empty");
      }

      await client.sendCommand("ENROLL_UI_STATE", { state: "ready" });
      clearTemplate();
      setTemporarySlots([]);
      setEnrollmentStarted(false);
      setPreparedSlot(null);
      setCaptureComplete(false);
      setSavedEnrollment(null);
      setMismatchCleanupPending(false);
      setOperatorId(null);
      setOperatorName("");
      setSimValidUntil("");
      setFingerPosition("RIGHT_THUMB");
      requestIdRef.current = null;
      window.sessionStorage.removeItem("atom_batch_request_id");
      await refreshDevice(client);
      setNotice("Enrollment failed. Seluruh sesi dibatalkan, temporary template telah dibersihkan. Silakan mulai enrollment baru.");
      setNoticeKind("error");
      appendLog("BATCH SESSION RESET · all temporary slots verified empty · ready for new enrollment");
    } catch (error) {
      // Never enable a new session while a sensor slot may still contain a temporary template.
      setNotice("Enrollment gagal dan sesi dibatalkan, tetapi cleanup belum tuntas: " +
        (error instanceof Error ? error.message : "unknown error") +
        ". Gunakan Recover temporary templates untuk memeriksa dan menyelesaikan cleanup.");
      setNoticeKind("error");
      setMismatchCleanupPending(true);
      appendLog("MISMATCH CLEANUP INCOMPLETE · " + (error instanceof Error ? error.message : "unknown"));
    }
  };

  const retryMismatchCleanup = async () => {
    const client = clientRef.current;
    if (!client || busy || !mismatchCleanupPending) return;
    setBusy(true);
    setNotice("Mengulangi cleanup seluruh temporary slot setelah enrollment gagal...");
    setNoticeKind("info");
    try {
      await client.sendCommand("ENROLL_CANCEL");
      const slotsToDelete = [...new Set([
        ...temporarySlots,
        ...Object.values(templateRef.current).map((template) => template?.metadata.slot ?? 0),
        preparedSlot ?? 0
      ])].filter((slot) => slot >= 3).sort((a, b) => b - a);
      for (const slot of slotsToDelete) {
        const cleanup = await client.sendCommand<{ deleted: boolean; verified_empty: boolean; slot: number }>(
          "ENROLL_DELETE_TEMPORARY", { slot }, 10000
        );
        if (!cleanup.data.deleted || !cleanup.data.verified_empty || cleanup.data.slot !== slot) {
          throw new Error("Temporary slot " + slot + " belum dapat diverifikasi kosong.");
        }
        appendLog("MISMATCH CLEANUP RETRY PASS · slot " + slot + " verified empty");
      }
      await client.sendCommand("ENROLL_UI_STATE", { state: "ready" });
      clearTemplate();
      setTemporarySlots([]);
      setEnrollmentStarted(false);
      setPreparedSlot(null);
      setCaptureComplete(false);
      setSavedEnrollment(null);
      setMismatchCleanupPending(false);
      setOperatorId(null);
      setOperatorName("");
      setSimValidUntil("");
      setFingerPosition("RIGHT_THUMB");
      requestIdRef.current = null;
      window.sessionStorage.removeItem("atom_batch_request_id");
      await refreshDevice(client);
      setNotice("Cleanup berhasil. Seluruh sesi dibatalkan dan Start Enrollment sudah aktif kembali.");
      setNoticeKind("success");
    } catch (error) {
      setNotice("Cleanup masih belum terverifikasi: " + (error instanceof Error ? error.message : "unknown"));
      setNoticeKind("error");
      appendLog("MISMATCH CLEANUP RETRY FAILED · " + (error instanceof Error ? error.message : "unknown"));
    } finally {
      setBusy(false);
    }
  };

  const runGuidedCapture = async () => {
    const client = clientRef.current;
    if (!client || !enrollmentStarted || !preparedSlot || busy || captureComplete) return;
    if (!operatorName.trim() || !simValidUntil) {
      setNotice("Isi nama operator dan tanggal berlaku SIM sebelum fingerprint capture.");
      setNoticeKind("error");
      return;
    }

    setBusy(true);
    const thumbLabel = fingerPosition === "RIGHT_THUMB" ? "right" : "left";
    setNotice("Place your " + thumbLabel + " thumb on the sensor.");
    setNoticeKind("info");
    try {
      const firstPrompt = await client.sendCommand("ENROLL_UI_STATE", { state: "prompt_first", finger_position: fingerPosition });
      if (firstPrompt.status !== "ok") throw new Error("Could not show first fingerprint prompt.");
      await waitForFingerState(client, true);
      const firstCapture = await client.sendCommand("ENROLL_CAPTURE_FIRST");
      if (firstCapture.status !== "ok") throw new Error("First fingerprint capture failed.");
      setNotice("Lift your " + thumbLabel + " thumb from the sensor.");
      const liftPrompt = await client.sendCommand("ENROLL_UI_STATE", { state: "lift_first", finger_position: fingerPosition });
      if (liftPrompt.status !== "ok") throw new Error("Could not show finger-removal prompt.");
      await waitForFingerState(client, false);

      setNotice("Place your " + thumbLabel + " thumb again on the sensor.");
      const secondPrompt = await client.sendCommand("ENROLL_UI_STATE", { state: "prompt_second", finger_position: fingerPosition });
      if (secondPrompt.status !== "ok") throw new Error("Could not show second fingerprint prompt.");
      await waitForFingerState(client, true);
      const secondCapture = await client.sendCommand("ENROLL_CAPTURE_SECOND");
      if (secondCapture.status !== "ok") throw new Error("Second fingerprint capture failed.");
      setNotice("Remove your finger from the sensor.");
      const removeSecondPrompt = await client.sendCommand("ENROLL_UI_STATE", { state: "remove_second", finger_position: fingerPosition });
      if (removeSecondPrompt.status !== "ok") throw new Error("Could not show second finger-removal prompt.");
      await waitForFingerState(client, false);

      const commit = await client.sendCommand<{ stored?: boolean; slot?: number; temporary?: boolean }>("ENROLL_COMMIT");
      if (!commit.data.stored || !commit.data.temporary || commit.data.slot !== preparedSlot) {
        throw new Error("Temporary fingerprint template was not committed safely.");
      }
      setCaptureComplete(true);
      setTemporarySlots((current) => current.includes(preparedSlot) ? current : [...current, preparedSlot]);

      setNotice("Fingerprint matched. Verifying template transfer...");
      const result = await exportStoredTemplate(client, preparedSlot);
      templateRef.current = { ...templateRef.current, [fingerPosition]: result };
      setVerified((current) => ({
        ...current,
        [fingerPosition]: {
          metadata: result.metadata,
          crc32Hex: result.crc32Hex,
          sha256Hex: result.sha256Hex
        }
      }));
      appendLog("CAPTURE + MATCH + EXPORT PASS · " + fingerPosition + " · temporary slot " + preparedSlot + " · CRC32 " + result.crc32Hex);

      if (fingerPosition === "RIGHT_THUMB") {
        const next = await client.sendCommand<{ prepared: boolean; slot: number; persistent: boolean }>("ENROLL_PREPARE");
        if (!next.data.prepared || next.data.persistent !== false || next.data.slot < 3 || next.data.slot === preparedSlot) {
          throw new Error("Jempol kanan sudah siap, tetapi slot temporary jempol kiri tidak dapat disiapkan.");
        }
        setFingerPosition("LEFT_THUMB");
        setPreparedSlot(next.data.slot);
        setCaptureComplete(false);
        setNotice("Jempol kanan berhasil direkam dan diverifikasi. Sekarang rekam jempol kiri.");
        setNoticeKind("success");
      } else {
        setCaptureComplete(true);
        setNotice("Kedua jempol berhasil direkam dan diverifikasi. Tekan Save Enrollment untuk menyimpan keduanya sekaligus.");
        setNoticeKind("success");
      }
    } catch (error) {
      const message = error instanceof Error ? error.message : "Fingerprint capture failed.";
      if (message.includes("FINGERPRINTS_DO_NOT_MATCH")) {
        await handleFingerprintMismatch(client);
        return;
      }
      setNotice(message);
      setNoticeKind("error");
      appendLog("GUIDED CAPTURE FAILED · " + message);
      if (fingerPosition === "RIGHT_THUMB" && templateRef.current.RIGHT_THUMB) {
        setCaptureComplete(false);
        setPreparedSlot(null);
      }
    } finally {
      setBusy(false);
    }
  };

  const recoverTemporaryTemplate = async () => {
    const client = clientRef.current;
    if (!client || busy || savedEnrollment) return;
    const slotsToRecover = [...temporarySlots].sort((a, b) => a - b);
    if (slotsToRecover.length === 0) return;
    setBusy(true);
    setNotice("Memulihkan kedua temporary template dari R503...");
    setNoticeKind("info");
    try {
      const positions = ["RIGHT_THUMB", "LEFT_THUMB"] as const;
      for (let index = 0; index < slotsToRecover.length; index += 1) {
        const slot = slotsToRecover[index]!;
        const position = positions[index];
        if (!position) throw new Error("Terdapat lebih dari dua temporary template; hentikan proses dan lakukan pemeriksaan.");
        const result = await exportStoredTemplate(client, slot);
        templateRef.current = { ...templateRef.current, [position]: result };
        setVerified((current) => ({
          ...current,
          [position]: { metadata: result.metadata, crc32Hex: result.crc32Hex, sha256Hex: result.sha256Hex }
        }));
      }
      if (slotsToRecover.length === 1) {
        setFingerPosition("LEFT_THUMB");
        if (!preparedSlot) {
          const next = await client.sendCommand<{ prepared: boolean; slot: number; persistent: boolean }>("ENROLL_PREPARE");
          if (!next.data.prepared || next.data.persistent !== false || next.data.slot < 3) {
            throw new Error("Template kanan berhasil dipulihkan, tetapi slot jempol kiri belum dapat disiapkan.");
          }
          setPreparedSlot(next.data.slot);
        }
        setCaptureComplete(false);
        setNotice("Template jempol kanan berhasil dipulihkan. Lanjutkan perekaman jempol kiri.");
      } else {
        setFingerPosition("LEFT_THUMB");
        setCaptureComplete(true);
        setNotice("Kedua temporary template berhasil dipulihkan dan diverifikasi. Siap disimpan sekaligus.");
      }
      setNoticeKind("success");
      appendLog("BATCH TEMPLATE RECOVERY PASS · " + slotsToRecover.length + " temporary slot(s)");
    } catch (error) {
      setNotice(error instanceof Error ? error.message : "Could not recover temporary templates.");
      setNoticeKind("error");
      appendLog("BATCH TEMPLATE RECOVERY FAILED · " + (error instanceof Error ? error.message : "unknown"));
    } finally {
      setBusy(false);
    }
  };

  const cleanupTemporaryTemplates = async () => {
    const client = clientRef.current;
    if (!client) throw new Error("USB device is disconnected; reconnect before sensor cleanup.");
    // Delete the later-allocated LEFT_THUMB slot first. If power/USB is lost
    // between deletions, the one remaining slot is unambiguously RIGHT_THUMB.
    const slotsToClean = [...new Set([
      ...temporarySlots,
      ...Object.values(templateRef.current).map((template) => template?.metadata.slot ?? 0)
    ])].filter((slot) => slot >= 3).sort((a, b) => b - a);
    for (const slot of slotsToClean) {
      const cleanup = await client.sendCommand<{ deleted: boolean; verified_empty: boolean; slot: number }>(
        "ENROLL_DELETE_TEMPORARY", { slot }, 10000
      );
      if (!cleanup.data.deleted || !cleanup.data.verified_empty || cleanup.data.slot !== slot) {
        throw new Error("Database saved, tetapi cleanup temporary slot " + slot + " belum terverifikasi.");
      }
      setTemporarySlots((current) => current.filter((item) => item !== slot));
      for (const position of ["RIGHT_THUMB", "LEFT_THUMB"] as const) {
        if (templateRef.current[position]?.metadata.slot === slot) {
          templateRef.current[position]?.bytes.fill(0);
          const next = { ...templateRef.current };
          delete next[position];
          templateRef.current = next;
          setVerified((current) => {
            const updated = { ...current };
            delete updated[position];
            return updated;
          });
        }
      }
      appendLog("SENSOR CLEANUP PASS · temporary slot " + slot + " verified empty");
    }

    const successScreen = await client.sendCommand("ENROLL_UI_STATE", { state: "success" });
    if (successScreen.status !== "ok") appendLog("OLED SUCCESS SCREEN WARNING · sensor cleanup is verified");
    clearTemplate(true);
    setTemporarySlots([]);
    setVerified({});
    setEnrollmentStarted(false);
    setPreparedSlot(null);
    setCaptureComplete(false);
    setSavedEnrollment(null);
    setOperatorId(null);
    setOperatorName("");
    setSimValidUntil("");
    setFingerPosition("RIGHT_THUMB");
    requestIdRef.current = null;
    window.sessionStorage.removeItem("atom_batch_request_id");
    setSuccessCooldown(true);
    setNotice("Enrollment completed. Kedua jempol berhasil disimpan dan temporary sensor slots telah dibersihkan.");
    setNoticeKind("success");
    window.setTimeout(() => {
      setSuccessCooldown(false);
      setNotice((current) => current.startsWith("Enrollment completed.")
        ? "Device ready for next operator."
        : current);
    }, 5000);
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
      "Batalkan enrollment? Semua temporary template yang sudah direkam akan dihapus dari R503 dan diverifikasi kosong. Tidak ada data yang disimpan ke database."
    );
    if (!confirmed) return;

    setBusy(true);
    setNotice("Membatalkan enrollment dan membersihkan temporary templates...");
    setNoticeKind("info");
    try {
      await client.sendCommand("ENROLL_CANCEL");
      // Keep partial-cancel recovery deterministic: remove LEFT_THUMB (higher slot) first.
      const slotsToClean = [...new Set(temporarySlots)].sort((a, b) => b - a);
      for (const slot of slotsToClean) {
        const cleanup = await client.sendCommand<{ deleted: boolean; verified_empty: boolean; slot: number }>(
          "ENROLL_DELETE_TEMPORARY", { slot }, 10000
        );
        if (!cleanup.data.deleted || !cleanup.data.verified_empty || cleanup.data.slot !== slot) {
          throw new Error("Cancel incomplete: temporary slot " + slot + " could not be verified empty.");
        }
        setTemporarySlots((current) => current.filter((item) => item !== slot));
        for (const position of ["RIGHT_THUMB", "LEFT_THUMB"] as const) {
          if (templateRef.current[position]?.metadata.slot === slot) {
            templateRef.current[position]?.bytes.fill(0);
            const next = { ...templateRef.current };
            delete next[position];
            templateRef.current = next;
          }
        }
      }
      await client.sendCommand("ENROLL_UI_STATE", { state: "ready" });
      clearTemplate();
      setTemporarySlots([]);
      setEnrollmentStarted(false);
      setPreparedSlot(null);
      setCaptureComplete(false);
      setOperatorName("");
      setSimValidUntil("");
      setOperatorId(null);
      setFingerPosition("RIGHT_THUMB");
      requestIdRef.current = null;
      window.sessionStorage.removeItem("atom_batch_request_id");
      setNotice("Enrollment dibatalkan. Semua temporary template telah dibersihkan.");
      setNoticeKind("success");
      appendLog("BATCH ENROLLMENT CANCELLED · all temporary slots verified empty");
      await refreshDevice(client);
    } catch (error) {
      setNotice(error instanceof Error ? error.message : "Enrollment cancellation failed.");
      setNoticeKind("error");
      appendLog("ENROLLMENT CANCEL FAILED · " + (error instanceof Error ? error.message : "unknown"));
    } finally {
      setBusy(false);
    }
  };

  const prepareLeftThumb = async () => {
    const client = clientRef.current;
    if (!client || busy || !enrollmentStarted || !verified.RIGHT_THUMB || preparedSlot) return;
    setBusy(true);
    try {
      const response = await client.sendCommand<{ prepared: boolean; slot: number; persistent: boolean }>("ENROLL_PREPARE");
      if (!response.data.prepared || response.data.persistent !== false || response.data.slot < 3) {
        throw new Error("Slot temporary untuk jempol kiri tidak tersedia.");
      }
      setFingerPosition("LEFT_THUMB");
      setPreparedSlot(response.data.slot);
      setCaptureComplete(false);
      setNotice("Jempol kanan sudah aman di temporary storage. Silakan rekam jempol kiri.");
      setNoticeKind("success");
    } catch (error) {
      setNotice(error instanceof Error ? error.message : "Gagal menyiapkan jempol kiri.");
      setNoticeKind("error");
    } finally {
      setBusy(false);
    }
  };

  const saveEnrollment = async () => {
    if (busy) return;
    if (savedEnrollment) {
      setBusy(true);
      setNotice("Database sudah mengonfirmasi kedua template. Melanjutkan verifikasi cleanup sensor...");
      setNoticeKind("info");
      try {
        await cleanupTemporaryTemplates();
      } catch (error) {
        setNotice(error instanceof Error ? error.message : "Sensor cleanup is still pending.");
        setNoticeKind("error");
        appendLog("SENSOR CLEANUP PENDING · " + (error instanceof Error ? error.message : "unknown"));
      } finally {
        setBusy(false);
      }
      return;
    }

    const right = templateRef.current.RIGHT_THUMB;
    const left = templateRef.current.LEFT_THUMB;
    if (!right || !left || !verified.RIGHT_THUMB || !verified.LEFT_THUMB) {
      setNotice("Kedua jempol harus selesai direkam dan lolos verifikasi sebelum Save Enrollment.");
      setNoticeKind("error");
      return;
    }
    if (!operatorName.trim() || !simValidUntil) {
      setNotice("Isi nama operator dan tanggal berlaku SIM sebelum menyimpan.");
      setNoticeKind("error");
      return;
    }

    setBusy(true);
    setNotice("Menyimpan RIGHT_THUMB dan LEFT_THUMB dalam satu transaksi database...");
    setNoticeKind("info");
    let databaseConfirmed = false;
    try {
      const requestId = requestIdRef.current ?? crypto.randomUUID();
      requestIdRef.current = requestId;
      window.sessionStorage.setItem("atom_batch_request_id", requestId);
      const result = await createBatchEnrollment({
        request_id: requestId,
        operator: { name: operatorName.trim(), sim_valid_until: simValidUntil },
        templates: [
          {
            finger_position: "RIGHT_THUMB",
            source: { device_id: device?.device_id ?? null, slot: right.metadata.slot },
            template: {
              encoding: "base64",
              format: right.metadata.template_format,
              length: right.bytes.length,
              crc32: right.crc32Hex,
              sha256: right.sha256Hex,
              data: encodeTemplateBase64(right.bytes)
            }
          },
          {
            finger_position: "LEFT_THUMB",
            source: { device_id: device?.device_id ?? null, slot: left.metadata.slot },
            template: {
              encoding: "base64",
              format: left.metadata.template_format,
              length: left.bytes.length,
              crc32: left.crc32Hex,
              sha256: left.sha256Hex,
              data: encodeTemplateBase64(left.bytes)
            }
          }
        ]
      });
      setSavedEnrollment(result);
      setOperatorId(result.operator.id);
      databaseConfirmed = true;
      appendLog("DATABASE BATCH SAVE PASS · operator " + result.operator.id + " · RIGHT_THUMB + LEFT_THUMB");
      setNotice("Kedua template berhasil disimpan dalam satu transaksi. Memverifikasi cleanup R503...");
      setNoticeKind("info");
      await cleanupTemporaryTemplates();
    } catch (error) {
      setNotice(error instanceof Error ? error.message : "Batch enrollment save or cleanup failed.");
      setNoticeKind("error");
      appendLog((databaseConfirmed ? "SENSOR CLEANUP FAILED · " : "DATABASE BATCH SAVE FAILED · ") +
        (error instanceof Error ? error.message : "unknown"));
    } finally {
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
    for (const template of Object.values(templateRef.current)) template?.bytes.fill(0);
    void clientRef.current?.disconnect();
  }, []);

  const canStartEnrollment = connected && sessionReady && !busy && !enrollmentStarted && !successCooldown;
  const verifiedFingerCount = Number(Boolean(verified.RIGHT_THUMB)) + Number(Boolean(verified.LEFT_THUMB));
  const canCapture = connected && sessionReady && enrollmentStarted && !busy && Boolean(preparedSlot) &&
    Boolean(operatorName.trim()) && Boolean(simValidUntil) && !captureComplete && !verified[fingerPosition];
  const canSaveEnrollment = (Boolean(verified.RIGHT_THUMB && verified.LEFT_THUMB) || Boolean(savedEnrollment)) && !busy;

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
          <p className="panel-description">Satu kali Start Enrollment untuk merekam jempol kanan dan kiri. Kedua template ditahan sementara di memori, lalu disimpan sekaligus dalam satu transaksi database.</p>
          <div className="integrity-grid">
            <div><span>Finger step</span><strong>{fingerPosition === "RIGHT_THUMB" ? "1 / 2 · RIGHT" : "2 / 2 · LEFT"}</strong></div>
            <div><span>Operator record</span><strong>{operatorId ? "ID " + operatorId : "New operator"}</strong></div>
            <div><span>Enrollment</span><strong>{savedEnrollment?.operator.enrollment_status === "complete" ? "DB COMPLETE · CLEANUP" : verifiedFingerCount + " / 2 CAPTURED"}</strong></div>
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
            {mismatchCleanupPending && (
              <button className="button secondary" onClick={() => void retryMismatchCleanup()} disabled={!connected || busy}>
                {busy ? "Cleaning..." : "Retry failed-session cleanup"}
              </button>
            )}
            {enrollmentStarted && temporarySlots.length > 0 && verifiedFingerCount < 2 && !savedEnrollment && !mismatchCleanupPending && (
              <button className="button secondary" onClick={() => void recoverTemporaryTemplate()} disabled={!connected || busy || temporarySlots.length === 0}>
                {busy ? "Recovering..." : "Recover temporary templates"}
              </button>
            )}
          </div>
          {enrollmentStarted && verified.RIGHT_THUMB && !preparedSlot && !verified.LEFT_THUMB && !savedEnrollment && (
            <button className="button secondary" onClick={() => void prepareLeftThumb()} disabled={busy || !connected}>
              {busy ? "Preparing..." : "Continue to Left Thumb"}
            </button>
          )}
          <div className="integrity-grid">
            <div><span>Temporary slot</span><strong>{preparedSlot ?? "—"}</strong></div>
            <div><span>Template size</span><strong>1536 <small>bytes</small></strong></div>
            <div><span>Capture</span><strong>{captureComplete ? "MATCHED" : fingerPosition + " · 2 CAPTURES"}</strong></div>
          </div>
          {(verifiedFingerCount > 0 || savedEnrollment) && (
            <div className="verification-result">
              {(["RIGHT_THUMB", "LEFT_THUMB"] as const).map((position) => {
                const item = verified[position];
                return item ? (
                  <div key={position}>
                    <div className="verification-title"><span className="check-icon">✓</span> {position.replace("_", " ")} · Integrity verified</div>
                    <div className="hash-row"><span>CRC32</span><code>{item.crc32Hex}</code></div>
                    <div className="hash-row"><span>SHA-256</span><code>{item.sha256Hex}</code></div>
                  </div>
                ) : null;
              })}
              {savedEnrollment ? (
                <>
                  <div className="metadata-note">Database confirmed · Operator ID {savedEnrollment.operator.id} · Templates {savedEnrollment.templates.map((item) => item.id).join(", ")}</div>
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
          <p className="panel-description">Isi metadata satu kali sebelum perekaman. Data operator dan kedua jempol akan disimpan bersama saat Save Enrollment ditekan.</p>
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