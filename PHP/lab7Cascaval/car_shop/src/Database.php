<?php

declare(strict_types=1);

namespace App;

use PDO;
use PDOException;
use RuntimeException;

/**
 * Класс для управления подключением к базе данных через PDO.
 */
class Database
{
    /**
     * Экземпляр подключения PDO.
     *
     * @var PDO|null
     */
    private static ?PDO $instance = null;

    /**
     * Возвращает активное подключение PDO (создаёт при первом обращении).
     *
     * @param array<string, mixed> $config Конфигурация подключения к БД
     * @return PDO
     * @throws RuntimeException Если подключение к БД не удалось
     */
    public static function getConnection(array $config): PDO
    {
        if (self::$instance instanceof PDO) {
            return self::$instance;
        }

        $host = (string) ($config['host'] ?? '127.0.0.1');
        $port = (string) ($config['port'] ?? '3306');
        $dbname = (string) ($config['dbname'] ?? '');
        $user = (string) ($config['user'] ?? 'root');
        $pass = (string) ($config['pass'] ?? '');
        $charset = (string) ($config['charset'] ?? 'utf8mb4');

        $dsn = sprintf(
            'mysql:host=%s;port=%s;dbname=%s;charset=%s',
            $host,
            $port,
            $dbname,
            $charset
        );

        $options = [
            PDO::ATTR_ERRMODE => PDO::ERRMODE_EXCEPTION,
            PDO::ATTR_DEFAULT_FETCH_MODE => PDO::FETCH_ASSOC,
            PDO::ATTR_EMULATE_PREPARES => false,
        ];

        try {
            self::$instance = new PDO($dsn, $user, $pass, $options);
        } catch (PDOException $e) {
            throw new RuntimeException('Ошибка подключения к базе данных: ' . $e->getMessage(), 0, $e);
        }

        return self::$instance;
    }
}