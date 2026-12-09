<?php
if (!$user) redirect('index.php?page=login');
include __DIR__ . '/../components/product_card.php';
$st = db()->prepare('SELECT p.* FROM products p JOIN likes l ON l.product_id = p.id WHERE l.user_id = ? ORDER BY p.name');
$st->execute([$user['id']]);
$products = $st->fetchAll();
$liked = array_column($products, 'id');
?>
<h1>Избранное</h1>
<?php if (!$products): ?>
    <p class="muted">Пока пусто. <a href="index.php?page=catalog">Выбрать кроссовки</a></p>
<?php else: ?>
    <div class="grid"><?php foreach ($products as $p) render_card($p, $liked); ?></div>
<?php endif; ?>
