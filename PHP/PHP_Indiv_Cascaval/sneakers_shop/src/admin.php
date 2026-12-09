<?php
/**
 * Точка входа админ-панели. Полностью отделена от index.php:
 * своя сессия (SHOP_ADMIN), свои страницы и компоненты (папка admin/).
 */
require __DIR__ . '/includes/session.php';
start_session('SHOP_ADMIN');

require __DIR__ . '/config/config.php';
require __DIR__ . '/includes/db.php';
require __DIR__ . '/includes/functions.php';

$admin = $_SESSION['admin'] ?? null;

// Каждый запрос проверяем, что аккаунт всё ещё существует и является админом
if ($admin) {
    $chk = db()->prepare('SELECT COUNT(*) FROM users WHERE id = ? AND role = "admin"');
    $chk->execute([$admin['id']]);
    if (!$chk->fetchColumn()) { unset($_SESSION['admin']); $admin = null; }
}

$allowed = ['login', 'logout', 'products', 'users', 'edit_product', 'edit_user'];
$page = $_GET['page'] ?? 'products';
if (!in_array($page, $allowed, true)) $page = 'products';
if (!$admin) $page = 'login';
elseif ($page === 'login') $page = 'products';

ob_start();
include __DIR__ . "/admin/pages/$page.php";
$content = ob_get_clean();
?>
<!DOCTYPE html>
<html lang="ru">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Админ-панель</title>
    <link rel="stylesheet" href="css/style.css">
</head>
<body class="admin-body">
<?php if ($admin) include __DIR__ . '/admin/components/nav.php'; ?>
<main class="container">
    <?php flash_show(); echo $content; ?>
</main>
</body>
</html>
