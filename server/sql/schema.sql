CREATE DATABASE IF NOT EXISTS smarthome_app DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
USE smarthome_app;

CREATE TABLE IF NOT EXISTS users (
    id INT AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(32) NOT NULL UNIQUE,
    setting VARCHAR(64) NOT NULL,
    encrypt VARCHAR(128) NOT NULL,
    status TINYINT NOT NULL DEFAULT 1,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    last_login_at TIMESTAMP NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS cameras (
    id INT AUTO_INCREMENT PRIMARY KEY,
    type TINYINT NOT NULL DEFAULT 0 COMMENT '0 gun camera, 1 ptz dome',
    serial_no VARCHAR(64) NOT NULL UNIQUE,
    name VARCHAR(64) NOT NULL,
    channels INT NOT NULL DEFAULT 1,
    ip VARCHAR(64) NOT NULL,
    rtsp VARCHAR(512) NOT NULL,
    rtmp VARCHAR(512) DEFAULT '',
    http_base VARCHAR(256) DEFAULT '',
    username VARCHAR(64) DEFAULT '',
    password VARCHAR(64) DEFAULT '',
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS recordings (
    id INT AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(128) NOT NULL,
    start_time DATETIME NOT NULL,
    end_time DATETIME NOT NULL,
    camera_id INT NOT NULL,
    channel INT NOT NULL DEFAULT 0,
    file_path VARCHAR(512) NOT NULL,
    playback_url VARCHAR(512) DEFAULT '',
    file_size BIGINT NOT NULL DEFAULT 0,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_record_time (camera_id, channel, start_time, end_time),
    CONSTRAINT fk_record_camera FOREIGN KEY (camera_id) REFERENCES cameras(id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS kitchen_sensors (
    id INT AUTO_INCREMENT PRIMARY KEY,
    device_id VARCHAR(64) NOT NULL,
    device_name VARCHAR(64) NOT NULL,
    temperature DOUBLE DEFAULT NULL,
    humidity DOUBLE DEFAULT NULL,
    smoke DOUBLE DEFAULT NULL,
    gas DOUBLE DEFAULT NULL,
    flame TINYINT DEFAULT 0,
    water_level DOUBLE DEFAULT NULL,
    status VARCHAR(32) NOT NULL DEFAULT 'normal',
    reported_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_kitchen_device_time (device_id, reported_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS operation_logs (
    id INT AUTO_INCREMENT PRIMARY KEY,
    user_id INT DEFAULT NULL,
    username VARCHAR(32) DEFAULT '',
    action VARCHAR(64) NOT NULL,
    detail TEXT,
    client_ip VARCHAR(64) DEFAULT '',
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_operation_time (created_at),
    CONSTRAINT fk_log_user FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS user_sessions (
    token CHAR(32) PRIMARY KEY,
    user_id INT NOT NULL,
    username VARCHAR(32) NOT NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    expires_at TIMESTAMP NOT NULL,
    INDEX idx_session_user (user_id),
    CONSTRAINT fk_session_user FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

INSERT INTO cameras (type, serial_no, name, channels, ip, rtsp, rtmp, http_base, username, password)
VALUES
    (1, 'demo-ptz-1921686100', '演示球机', 2, '192.168.6.100',
     'rtsp://admin:admin@192.168.6.100/live/chn=0',
     'rtmp://192.168.6.100:1935/hlsram/live1',
     'http://192.168.6.100', 'admin', 'admin'),
    (0, 'demo-gun-1921686110', '演示枪机', 1, '192.168.6.110',
     'rtsp://admin:admin@192.168.6.110/live/chn=0',
     '', 'http://192.168.6.110', 'admin', 'admin')
ON DUPLICATE KEY UPDATE
    name = VALUES(name),
    rtsp = VALUES(rtsp),
    rtmp = VALUES(rtmp),
    http_base = VALUES(http_base);

INSERT INTO kitchen_sensors
    (device_id, device_name, temperature, humidity, smoke, gas, flame, water_level, status)
VALUES
    ('kitchen-001', '厨房环境传感器', 25.5, 48.0, 0.02, 0.01, 0, 72.5, 'normal')
ON DUPLICATE KEY UPDATE device_name = VALUES(device_name);
