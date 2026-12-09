<?php
$id = (int)($_GET['id'] ?? 0);
$st = db()->prepare('SELECT * FROM products WHERE id = ?');
$st->execute([$id]);
$p = $st->fetch();
if (!$p) { http_response_code(404); echo '<h1>Товар не найден</h1><a href="index.php?page=catalog">← В каталог</a>'; return; }

$likes = db()->prepare('SELECT COUNT(*) FROM likes WHERE product_id = ?');
$likes->execute([$id]);
$likesCount = (int)$likes->fetchColumn();
$isLiked = in_array($id, liked_ids($user));
$back = 'index.php?page=product&id=' . $id;
?>
<a href="index.php?page=catalog">← В каталог</a>
<div class="product">
    <div class="product-img">
        <?php if ($p['image']): ?><img src="<?= e($p['image']) ?>" alt="<?= e($p['name']) ?>"><?php else: ?><div class="no-img big">👟</div><?php endif; ?>
    </div>
    <div class="product-info">
        <h1><?= e($p['name']) ?></h1>
        <p class="muted"><?= e($p['brand']) ?> · <?= e($p['category']) ?> · <?= e(GENDERS[$p['gender']]) ?></p>
        <p class="price big-price"><?= price($p['price']) ?></p>
        <p><?= nl2br(e($p['description'])) ?></p>
        <p class="muted">❤ Лайков: <?= $likesCount ?></p>

        <?php if ($user): ?>
        <form method="post" action="index.php?page=action" class="row">
            <?= csrf_field() ?>
            <input type="hidden" name="act" value="cart_add">
            <input type="hidden" name="product_id" value="<?= $id ?>">
            <input type="hidden" name="back" value="<?= e($back) ?>">
            <label>Размер:
                <select name="size"><?php foreach (SIZES as $s): ?><option><?= $s ?></option><?php endforeach; ?></select>
            </label>
            <button class="btn">🛒 В корзину</button>
        </form>
        <form method="post" action="index.php?page=action">
            <?= csrf_field() ?>
            <input type="hidden" name="act" value="like">
            <input type="hidden" name="product_id" value="<?= $id ?>">
            <input type="hidden" name="back" value="<?= e($back) ?>">
            <button class="btn gray"><?= $isLiked ? '❤ Убрать из избранного' : '🤍 В избранное' ?></button>
        </form>
        <?php else: ?>
            <p><a href="index.php?page=login">Войдите</a>, чтобы добавить в корзину или избранное.</p>
        <?php endif; ?>
    </div>
</div>
