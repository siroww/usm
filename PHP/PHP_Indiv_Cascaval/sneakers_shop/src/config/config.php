<?php
/** Настройки подключения к БД (XAMPP по умолчанию: root без пароля) */
const DB_NAME = 'sneakers_shop';
const DB_USER = 'root';
const DB_HOST = '127.0.0.1';
const DB_PORT = 3306;
const DB_PASS = '';

/** Секретный код, который нужно ввести при регистрации администратора */
const ADMIN_CODE = 'ADMIN2026';

const BRANDS = ['Nike', 'Adidas', 'Puma', 'New Balance', 'Reebok', 'Converse'];
const CATEGORIES = ['Бег', 'Лайфстайл', 'Баскетбол', 'Футбол'];
const GENDERS = ['men' => 'Мужские', 'women' => 'Женские', 'unisex' => 'Унисекс'];
const SIZES = [36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47];
