<?php
/**
 * Запускает сессию с ограниченным временем жизни.
 *
 * @param string $name имя сессии (SHOP_USER или SHOP_ADMIN)
 * @param int    $ttl  время бездействия в секундах, по умолчанию 1 час
 */
function start_session(string $name, int $ttl = 3600): void
{
    session_name($name);
    ini_set('session.gc_maxlifetime', (string)$ttl);
    session_set_cookie_params([
        'lifetime' => $ttl,
        'path'     => '/',
        'httponly' => true,
        'samesite' => 'Lax',
    ]);
    session_start();

    // Если с последнего запроса прошло больше часа — сессия сбрасывается
    if (isset($_SESSION['last_activity']) && time() - $_SESSION['last_activity'] > $ttl) {
        session_unset();
        session_destroy();
        session_start();
        session_regenerate_id(true);
    }
    $_SESSION['last_activity'] = time();
}