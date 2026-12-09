<div class="toolbar">
    <div>
        <h1>Каталог автомобилей</h1>
        <p class="muted">Найдено: <?= count($cars) ?></p>
    </div>
    <form class="search-form" method="get" action="index.php">
        <input type="hidden" name="template" value="<?= htmlspecialchars($template, ENT_QUOTES, 'UTF-8') ?>">
        <input type="search" name="q" value="<?= htmlspecialchars($query, ENT_QUOTES, 'UTF-8') ?>" placeholder="Модель, бренд, год или описание">
        <button type="submit">Найти</button>
    </form>
</div>
<?php if ($cars === []): ?>
    <div class="empty">
        <p>Пока нет автомобилей по вашему запросу.</p>
        <a class="btn" href="create.php?template=<?= htmlspecialchars($template, ENT_QUOTES, 'UTF-8') ?>">Добавить автомобиль</a>
    </div>
<?php else: ?>
    <section class="grid" aria-label="Список автомобилей">
        <?php foreach ($cars as $car): ?>
            <article class="card">
                <?php $imageUrl = (string)($car['image_url'] ?? ''); ?>
                <?php if ($imageUrl !== ''): ?>
                    <img class="car-image" src="<?= htmlspecialchars($imageUrl, ENT_QUOTES, 'UTF-8') ?>" alt="<?= htmlspecialchars((string)($car['brand_name'] ?? '') . ' ' . (string)($car['model'] ?? ''), ENT_QUOTES, 'UTF-8') ?>">
                <?php else: ?>
                    <div class="image-placeholder" aria-hidden="true">AUTO</div>
                <?php endif; ?>
                <div class="card-body">
                    <h2><?= htmlspecialchars($car['brand_name'] . ' ' . $car['model'], ENT_QUOTES, 'UTF-8') ?></h2>
                    <div class="car-meta">
                        <span><?= (int)$car['year'] ?></span>
                        <span class="price"><?= number_format((float)$car['price'], 2, '.', ' ') ?> $</span>
                    </div>
                    <?php $description = (string)($car['description'] ?? ''); ?>
                    <?php if ($description !== ''): ?>
                        <p class="description"><?= htmlspecialchars($description, ENT_QUOTES, 'UTF-8') ?></p>
                    <?php endif; ?>
                    <div class="actions">
                        <form method="post" action="src/handler.php">
                            <input type="hidden" name="csrf_token" value="<?= htmlspecialchars($csrf_token, ENT_QUOTES, 'UTF-8') ?>">
                            <input type="hidden" name="template" value="<?= htmlspecialchars($template, ENT_QUOTES, 'UTF-8') ?>">
                            <input type="hidden" name="action" value="like">
                            <input type="hidden" name="car_id" value="<?= (int)$car['id'] ?>">
                            <button class="btn secondary" type="submit"><?= isset($likes[$car['id']]) ? '♥ В избранном' : '♡ Нравится' ?></button>
                        </form>
                        <form method="post" action="src/handler.php">
                            <input type="hidden" name="csrf_token" value="<?= htmlspecialchars($csrf_token, ENT_QUOTES, 'UTF-8') ?>">
                            <input type="hidden" name="template" value="<?= htmlspecialchars($template, ENT_QUOTES, 'UTF-8') ?>">
                            <input type="hidden" name="action" value="cart_add">
                            <input type="hidden" name="car_id" value="<?= (int)$car['id'] ?>">
                            <button type="submit">В корзину<?= isset($cart[$car['id']]) ? ' (' . (int)$cart[$car['id']] . ')' : '' ?></button>
                        </form>
                        <a class="btn secondary" href="edit.php?id=<?= (int)$car['id'] ?>&amp;template=<?= htmlspecialchars($template, ENT_QUOTES, 'UTF-8') ?>">Редактировать</a>
                        <form method="post" action="src/handler.php" onsubmit="return confirm('Удалить автомобиль?')">
                            <input type="hidden" name="csrf_token" value="<?= htmlspecialchars($csrf_token, ENT_QUOTES, 'UTF-8') ?>">
                            <input type="hidden" name="template" value="<?= htmlspecialchars($template, ENT_QUOTES, 'UTF-8') ?>">
                            <input type="hidden" name="action" value="delete">
                            <input type="hidden" name="car_id" value="<?= (int)$car['id'] ?>">
                            <button class="btn danger" type="submit">Удалить</button>
                        </form>
                    </div>
                </div>
            </article>
        <?php endforeach; ?>
    </section>
<?php endif; ?>
