UPDATE lecturas SET turbidez = NULL WHERE turbidez > 100;

ALTER TABLE lecturas
  MODIFY COLUMN turbidez DECIMAL(5,2) NULL COMMENT 'Turbidez en % (0 = agua limpia, 100 = opaca)';

INSERT IGNORE INTO schema_migraciones (version, nombre, aplicada)
VALUES ('007', 'turbidez_porcentaje', UTC_TIMESTAMP(3));
