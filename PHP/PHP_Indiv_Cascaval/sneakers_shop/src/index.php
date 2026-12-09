<?php
/**
 * Точка входа пользовательской части магазина.
 * Страницы лежат в pages/, части интерфейса — в components/.
 */
require __DIR__ . '/includes/session.php';
start_session('SHOP_USER');

require __DIR__ . '/config/config.php';
require __DIR__ . '/includes/db.php';
require __DIR__ . '/includes/functions.php';

$user = $_SESSION['user'] ?? null;

/** ID товаров, которые лайкнул пользователь. */
function liked_ids(?array $user): array
{
    if (!$user) return [];
    $st = db()->prepare('SELECT product_id FROM likes WHERE user_id = ?');
    $st->execute([$user['id']]);
    return $st->fetchAll(PDO::FETCH_COLUMN);
}

$allowed = ['home', 'catalog', 'product', 'login', 'register', 'cart', 'likes', 'action', 'logout'];
$page = $_GET['page'] ?? 'home';
if (!in_array($page, $allowed, true)) $page = 'home';

ob_start();
include __DIR__ . "/pages/$page.php";
$content = ob_get_clean();
?>
<!DOCTYPE html>
<html lang="ru">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>SneakerShop</title>
    <link rel="stylesheet" href="css/style.css">
</head>
<body>
<?php include __DIR__ . '/components/navbar.php'; ?>
<main class="container">
    <?php flash_show(); echo $content; ?>
</main>
<?php include __DIR__ . '/components/footer.php'; ?>
</body>
</html>
