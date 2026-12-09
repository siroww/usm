<?php
include __DIR__ . '/../components/product_card.php';
$liked = liked_ids($user);
$new = db()->query('SELECT * FROM products ORDER BY created_at DESC, id DESC LIMIT 4')->fetchAll();
$popular = db()->query('SELECT p.*, COUNT(l.product_id) AS c FROM products p
    LEFT JOIN likes l ON l.product_id = p.id GROUP BY p.id ORDER BY c DESC, p.id LIMIT 4')->fetchAll();
$brands = db()->query('SELECT brand, COUNT(*) AS n FROM products GROUP BY brand ORDER BY brand')->fetchAll();
?>
<section class="hero">
    <h1>Кроссовки на любой вкус</h1>
    <p>Выбирайте, сохраняйте в избранное и добавляйте в корзину.</p>
    <a class="btn" href="index.php?page=catalog">Перейти в каталог</a>
</section>

<h2>Новинки</h2>
<div class="grid"><?php foreach ($new as $p) render_card($p, $liked, (bool)$user); ?></div>

<h2>Популярные</h2>
<div class="grid"><?php foreach ($popular as $p) render_card($p, $liked, (bool)$user); ?></div>

<h2>Бренды</h2>
<div class="brands">
    <?php foreach ($brands as $b): ?>
        <a class="tag" href="index.php?page=catalog&brand=<?= urlencode($b['brand']) ?>"><?= e($b['brand']) ?> (<?= (int)$b['n'] ?>)</a>
    <?php endforeach; ?>
</div>
