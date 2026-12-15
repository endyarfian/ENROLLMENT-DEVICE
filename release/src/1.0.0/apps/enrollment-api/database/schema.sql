-- A.T.O.M. Enrolment Device 1.0
-- P8.5 local development schema for XAMPP MariaDB / MySQL.
-- Run this file in phpMyAdmin or the XAMPP MySQL/MariaDB client.
-- Biometric template bytes are sensitive data. Restrict database access.

CREATE DATABASE IF NOT EXISTS atomic_enrollment
  CHARACTER SET utf8mb4
  COLLATE utf8mb4_unicode_ci;

USE atomic_enrollment;

CREATE TABLE IF NOT EXISTS enrollment_operators (
  id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  operator_name VARCHAR(120) NOT NULL,
  sim_valid_until DATE NOT NULL,
  status ENUM('active', 'suspended') NOT NULL DEFAULT 'active',
  enrollment_status ENUM('incomplete', 'complete') NOT NULL DEFAULT 'incomplete',
  created_at DATETIME(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  updated_at DATETIME(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3)
    ON UPDATE CURRENT_TIMESTAMP(3),
  PRIMARY KEY (id),
  KEY idx_operator_name (operator_name),
  KEY idx_operator_sim_valid_until (sim_valid_until),
  KEY idx_operator_status (status)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS biometric_templates (
  id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  operator_id BIGINT UNSIGNED NOT NULL,
  finger_position ENUM('RIGHT_THUMB', 'LEFT_THUMB') NOT NULL,
  sensor_model VARCHAR(32) NOT NULL DEFAULT 'GROW-R503',
  template_format VARCHAR(64) NOT NULL,
  template_length SMALLINT UNSIGNED NOT NULL,
  template_data VARBINARY(1536) NOT NULL,
  sha256 BINARY(32) NOT NULL,
  crc32 CHAR(8) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  source_device_id VARCHAR(64) NULL,
  source_slot TINYINT UNSIGNED NOT NULL,
  created_at DATETIME(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  PRIMARY KEY (id),
  KEY idx_template_operator_id (operator_id),
  UNIQUE KEY uq_operator_finger_position (operator_id, finger_position),
  KEY idx_template_sha256 (sha256),
  KEY idx_template_source (source_device_id, source_slot),
  CONSTRAINT fk_template_operator FOREIGN KEY (operator_id)
    REFERENCES enrollment_operators(id)
    ON UPDATE RESTRICT ON DELETE RESTRICT
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS enrollment_audit_logs (
  id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  event_type VARCHAR(40) NOT NULL,
  operator_id BIGINT UNSIGNED NULL,
  template_id BIGINT UNSIGNED NULL,
  source_device_id VARCHAR(64) NULL,
  source_slot TINYINT UNSIGNED NULL,
  request_id CHAR(36) CHARACTER SET ascii COLLATE ascii_bin NULL,
  details TEXT NULL,
  created_at DATETIME(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  PRIMARY KEY (id),
  UNIQUE KEY uq_audit_request_id (request_id),
  KEY idx_audit_operator_created (operator_id, created_at),
  KEY idx_audit_event_created (event_type, created_at),
  CONSTRAINT fk_audit_operator FOREIGN KEY (operator_id)
    REFERENCES enrollment_operators(id)
    ON UPDATE RESTRICT ON DELETE SET NULL,
  CONSTRAINT fk_audit_template FOREIGN KEY (template_id)
    REFERENCES biometric_templates(id)
    ON UPDATE RESTRICT ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
