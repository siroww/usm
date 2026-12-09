<?php
/** Обработчик POST-действий: лайк, корзина. */
if ($_SERVER['REQUEST_METHOD'] !== 'POST') redirect('index.php');
csrf_check();
if (!$user) { flash_set('Сначала войдите в аккаунт', 'err'); redirect('index.php?page=login'); }

$back = $_POST['back'] ?? 'index.php';
if (!str_starts_with($back, 'index.php')) $back = 'index.php';
$act = $_POST['act'] ?? '';
$pid = (int)($_POST['product_id'] ?? 0);
$uid = $user['id'];

if ($act === 'like' || $act === 'cart_add') {
    $chk = db()->prepare('SELECT COUNT(*) FROM products WHERE id = ?');
    $chk->execute([$pid]);
    if (!$chk->fetchColumn()) { flash_set('Товар не найден', 'err'); redirect($back); }
}

if ($act === 'like') {
    $del = db()->prepare('DELETE FROM likes WHERE user_id = ? AND product_id = ?');
    $del->execute([$uid, $pid]);
    if ($del->rowCount() === 0) {
        db()->prepare('INSERT INTO likes (user_id, product_id) VALUES (?, ?)')->execute([$uid, $pid]);
    }
} elseif ($act === 'cart_add') {
    $size = (int)($_POST['size'] ?? 0);
    if (!in_array($size, SIZES, true)) { flash_set('Выберите размер', 'err'); redirect($back); }
    db()->prepare('INSERT INTO cart (user_id, product_id, size, qty) VALUES (?, ?, ?, 1)
        ON DUPLICATE KEY UPDATE qty = qty + 1')->execute([$uid, $pid, $size]);
    flash_set('Товар добавлен в корзину');
} elseif ($act === 'cart_remove') {
    db()->prepare('DELETE FROM cart WHERE id = ? AND user_id = ?')->execute([(int)($_POST['cart_id'] ?? 0), $uid]);
} elseif ($act === 'cart_clear') {
    db()->prepare('DELETE FROM cart WHERE user_id = ?')->execute([$uid]);
}
redirect($back);
