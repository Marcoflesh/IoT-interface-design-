DELETE FROM lecturas
WHERE dispositivo LIKE 'esp32-sim%'
   OR dispositivo IN (SELECT id FROM dispositivos WHERE simulado = 1);

DELETE FROM calibraciones
WHERE dispositivo LIKE 'esp32-sim%'
   OR dispositivo IN (SELECT id FROM dispositivos WHERE simulado = 1);

DELETE FROM dispositivos
WHERE id LIKE 'esp32-sim%' OR simulado = 1;

INSERT IGNORE INTO schema_migraciones (version, nombre, aplicada)
VALUES ('004', 'retirar_simulador', UTC_TIMESTAMP(3));
