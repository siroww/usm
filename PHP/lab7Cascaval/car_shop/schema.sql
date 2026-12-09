CREATE DATABASE IF NOT EXISTS auto_catalog
    CHARACTER SET utf8mb4
    COLLATE utf8mb4_unicode_ci;

USE auto_catalog;

CREATE TABLE IF NOT EXISTS brands (
    id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(80) NOT NULL UNIQUE
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS cars (
    id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
    brand_id INT UNSIGNED NOT NULL,
    model VARCHAR(120) NOT NULL,
    year SMALLINT UNSIGNED NOT NULL,
    price DECIMAL(12, 2) NOT NULL,
    description TEXT NOT NULL,
    image_url VARCHAR(2048) NOT NULL DEFAULT '',
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT fk_cars_brand FOREIGN KEY (brand_id)
        REFERENCES brands (id) ON UPDATE CASCADE ON DELETE RESTRICT,
    INDEX idx_cars_model (model),
    INDEX idx_cars_year (year)
) ENGINE=InnoDB;

INSERT IGNORE INTO brands (name) VALUES
    ('Toyota'),
    ('BMW'),
    ('Mercedes-Benz'),
    ('Honda'),
    ('Ford'),
    ('Volkswagen'),
    ('Audi'),
    ('Lexus'),
    ('Hyundai'),
    ('Tesla');
