<h1><?= htmlspecialchars($heading, ENT_QUOTES, 'UTF-8') ?></h1>
<form class="form-card" method="post" action="src/handler.php">
    <input type="hidden" name="csrf_token" value="<?= htmlspecialchars($csrf_token, ENT_QUOTES, 'UTF-8') ?>">
    <input type="hidden" name="template" value="<?= htmlspecialchars($template, ENT_QUOTES, 'UTF-8') ?>">
    <input type="hidden" name="action" value="<?= htmlspecialchars($action, ENT_QUOTES, 'UTF-8') ?>">
    <?php if ($car_id !== null): ?>
        <input type="hidden" name="car_id" value="<?= (int)$car_id ?>">
    <?php endif; ?>
    <div class="field">
        <label for="brand_id">Марка</label>
        <select id="brand_id" name="brand_id" required>
            <option value="">Выберите марку</option>
            <?php foreach ($brands as $brand): ?>
                <option value="<?= (int)$brand['id'] ?>" <?= (string)$form_data['brand_id'] === (string)$brand['id'] ? 'selected' : '' ?>><?= htmlspecialchars($brand['name'], ENT_QUOTES, 'UTF-8') ?></option>
            <?php endforeach; ?>
        </select>
        <?php if (isset($errors['brand_id'])): ?><small class="error"><?= htmlspecialchars($errors['brand_id'], ENT_QUOTES, 'UTF-8') ?></small><?php endif; ?>
    </div>
    <div class="field">
        <label for="model">Модель</label>
        <input id="model" name="model" maxlength="120" required value="<?= htmlspecialchars($form_data['model'], ENT_QUOTES, 'UTF-8') ?>">
        <?php if (isset($errors['model'])): ?><small class="error"><?= htmlspecialchars($errors['model'], ENT_QUOTES, 'UTF-8') ?></small><?php endif; ?>
    </div>
    <div class="field">
        <label for="year">Год выпуска</label>
        <input id="year" type="number" name="year" min="1886" max="<?= (int)date('Y') + 1 ?>" required value="<?= htmlspecialchars($form_data['year'], ENT_QUOTES, 'UTF-8') ?>">
        <?php if (isset($errors['year'])): ?><small class="error"><?= htmlspecialchars($errors['year'], ENT_QUOTES, 'UTF-8') ?></small><?php endif; ?>
    </div>
    <div class="field">
        <label for="price">Цена, $</label>
        <input id="price" type="number" name="price" min="0.01" max="9999999999" step="0.01" required value="<?= htmlspecialchars($form_data['price'], ENT_QUOTES, 'UTF-8') ?>">
        <?php if (isset($errors['price'])): ?><small class="error"><?= htmlspecialchars($errors['price'], ENT_QUOTES, 'UTF-8') ?></small><?php endif; ?>
    </div>
    <div class="field">
        <label for="image_url">Ссылка на изображение (необязательно)</label>
        <input id="image_url" type="url" name="image_url" maxlength="2048" value="<?= htmlspecialchars($form_data['image_url'], ENT_QUOTES, 'UTF-8') ?>">
        <?php if (isset($errors['image_url'])): ?><small class="error"><?= htmlspecialchars($errors['image_url'], ENT_QUOTES, 'UTF-8') ?></small><?php endif; ?>
    </div>
    <div class="field">
        <label for="description">Описание</label>
        <textarea id="description" name="description" maxlength="5000"><?= htmlspecialchars($form_data['description'], ENT_QUOTES, 'UTF-8') ?></textarea>
        <?php if (isset($errors['description'])): ?><small class="error"><?= htmlspecialchars($errors['description'], ENT_QUOTES, 'UTF-8') ?></small><?php endif; ?>
    </div>
    <div class="actions">
        <button type="submit"><?= $action === 'create' ? 'Добавить автомобиль' : 'Сохранить изменения' ?></button>
        <a class="btn secondary" href="index.php?template=<?= htmlspecialchars($template, ENT_QUOTES, 'UTF-8') ?>">Отмена</a>
    </div>
</form>
