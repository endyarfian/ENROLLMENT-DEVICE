-- A.T.O.M. Enrollment Device 1.0.0
-- Migration 002: support RIGHT_THUMB and LEFT_THUMB under one operator.
-- BACK UP atomic_enrollment before running. Execute this migration exactly once.
-- Existing single-template enrollments are classified as RIGHT_THUMB because
-- the previous guided enrollment flow explicitly requested the right thumb.
-- Review the preflight query first: it must return no operator with >1 template.

USE atomic_enrollment;

SELECT operator_id, COUNT(*) AS template_count
FROM biometric_templates
GROUP BY operator_id
HAVING COUNT(*) > 1;

ALTER TABLE enrollment_operators
  ADD COLUMN enrollment_status ENUM('incomplete', 'complete')
  NOT NULL DEFAULT 'incomplete' AFTER status;

ALTER TABLE biometric_templates
  ADD COLUMN finger_position ENUM('RIGHT_THUMB', 'LEFT_THUMB')
  NOT NULL DEFAULT 'RIGHT_THUMB' AFTER operator_id;

ALTER TABLE biometric_templates
  ADD UNIQUE KEY uq_operator_finger_position (operator_id, finger_position);

UPDATE enrollment_operators o
LEFT JOIN (
  SELECT operator_id, COUNT(*) AS fingerprint_count
  FROM biometric_templates
  GROUP BY operator_id
) t ON t.operator_id = o.id
SET o.enrollment_status = CASE
  WHEN COALESCE(t.fingerprint_count, 0) >= 2 THEN 'complete'
  ELSE 'incomplete'
END;

-- Verify migration:
SELECT o.id AS operator_id, o.operator_name, o.enrollment_status,
       t.finger_position, t.id AS template_id
FROM enrollment_operators o
LEFT JOIN biometric_templates t ON t.operator_id = o.id
ORDER BY o.id, FIELD(t.finger_position, 'RIGHT_THUMB', 'LEFT_THUMB');
