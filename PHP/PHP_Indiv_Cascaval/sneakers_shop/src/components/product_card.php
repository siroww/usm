<?php
/**
 * Выводит карточку товара. Клик по карточке открывает страницу товара.
 *
 * @param array $p       строка из таблицы products
 * @param array $liked   список ID лайкнутых товаров
 * @param bool  $canLike показывать ли кнопку лайка
 */
function render_card(array $p, array $liked = [], bool $canLike = true): void
{
    $isLiked = in_array($p['id'], $liked);
    ?>
    <div class="card">
        <a href="index.php?page=product&id=<?= (int)$p['id'] ?>" class="card-link">
            <?php if ($p['image']): ?>
                <img src="<?= e($p['image']) ?>" alt="<?= e($p['name']) ?>">
            <?php else: ?>
                <div class="no-img">👟</div>
            <?php endif; ?>
            <h3><?= e($p['name']) ?></h3>
            <p class="muted"><?= e($p['brand']) ?> · <?= e($p['category']) ?></p>
            <p class="price"><?= price($p['price']) ?></p>
        </a>
        <?php if ($canLike): ?>
        <form method="post" action="index.php?page=action">
            <?= csrf_field() ?>
            <input type="hidden" name="act" value="like">
            <input type="hidden" name="product_id" value="<?= (int)$p['id'] ?>">
            <?php $qs = $_SERVER['QUERY_STRING'] ?? ''; ?>
            <input type="hidden" name="back" value="<?= e('index.php' . ($qs !== '' ? '?' . $qs : '')) ?>">
            <button class="btn-small"><?= $isLiked ? '❤ Убрать' : 'В избранное' ?></button>
        </form>
        <?php endif; ?>
    </div>
    <?php
}
