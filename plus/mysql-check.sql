-- Scratch verification only: TEMPORARY table, never touches charxml or user databases.
CREATE TEMPORARY TABLE codex_charxml_cas_check (
  id BIGINT NOT NULL PRIMARY KEY,
  xml_data LONGTEXT NOT NULL
);
INSERT INTO codex_charxml_cas_check VALUES (1, '<char name="Alpha"/>');
UPDATE codex_charxml_cas_check SET xml_data = '<char name="stale"/>' WHERE id = 1 AND BINARY xml_data = BINARY '<char name="alpha"/>';
SET @stale_rows = ROW_COUNT();
UPDATE codex_charxml_cas_check SET xml_data = '<char name="Beta"/>' WHERE id = 1 AND BINARY xml_data = BINARY '<char name="Alpha"/>';
SET @winner_rows = ROW_COUNT();
UPDATE codex_charxml_cas_check SET xml_data = '<char name="stale"/>' WHERE id = 1 AND BINARY xml_data = BINARY '<char name="beta"/>';
SET @case_only_rows = ROW_COUNT();
SELECT IF(@stale_rows = 0 AND @winner_rows = 1 AND @case_only_rows = 0, 'PASS', 'FAIL') AS cas_assertion;
DROP TEMPORARY TABLE codex_charxml_cas_check;
