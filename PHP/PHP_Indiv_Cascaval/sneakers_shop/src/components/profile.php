<?php
/** Небольшая вставка профиля: ник, корзина, лайки, выход. */
if ($user):
    $cnt = db()->prepare('SELECT COALESCE(SUM(qty),0) FROM cart WHERE user_id = ?');
    $cnt->execute([$user['id']]);
    $cartCount = (int)$cnt->fetchColumn();
    $lk = db()->prepare('SELECT COUNT(*) FROM likes WHERE user_id = ?');
    $lk->execute([$user['id']]);
    $likeCount = (int)$lk->fetchColumn();
?>
<div class="profile">
    <span class="nick">👤 <?= e($user['username']) ?></span>
    <a href="index.php?page=cart">🛒 Корзина (<?= $cartCount ?>)</a>
    <a href="index.php?page=likes">❤ Лайки (<?= $likeCount ?>)</a>
    <a href="index.php?page=logout">Выйти</a>
</div>
<?php else: ?>
<div class="profile">
    <a href="index.php?page=login">Вход</a>
    <a href="index.php?page=register">Регистрация</a>
</div>
<?php endif; ?>
