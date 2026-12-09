<h1>Корзина</h1>
<?php if ($cars === []): ?>
    <div class="empty">Корзина пуста. <a href="index.php?template=<?= htmlspecialchars($template, ENT_QUOTES, 'UTF-8') ?>">Перейти в каталог</a></div>
<?php else: ?>
    <div class="cart-list">
        <?php foreach ($cars as $car): ?>
            <article class="cart-row">
                <div>
                    <strong><?= htmlspecialchars($car['brand_name'] . ' ' . $car['model'], ENT_QUOTES, 'UTF-8') ?></strong>
                    <div class="muted"><?= (int)$car['year'] ?> · <?= (int)$car['quantity'] ?> шт. · <?= number_format((float)$car['price'], 2, '.', ' ') ?> $ за авто</div>
                </div>
                <div class="actions">
                    <strong><?= number_format((float)$car['price'] * $car['quantity'], 2, '.', ' ') ?> $</strong>
                    <form method="post" action="src/handler.php">
                        <input type="hidden" name="csrf_token" value="<?= htmlspecialchars($csrf_token, ENT_QUOTES, 'UTF-8') ?>">
                        <input type="hidden" name="template" value="<?= htmlspecialchars($template, ENT_QUOTES, 'UTF-8') ?>">
                        <input type="hidden" name="action" value="cart_remove">
                        <input type="hidden" name="car_id" value="<?= (int)$car['id'] ?>">
                        <button class="btn danger" type="submit">Убрать</button>
                    </form>
                </div>
            </article>
        <?php endforeach; ?>
    </div>
    <p class="cart-total">Итого: <?= number_format($total, 2, '.', ' ') ?> $</p>
<?php endif; ?>
