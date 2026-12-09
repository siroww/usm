<?php
/**
 * Форма товара (создание и редактирование).
 * Ожидает: $form (значения), $errors (ошибки), $act ('add' | 'edit'), $formAction (URL).
 * 7 полей: текст, select x2, radio, число, textarea, URL.
 */
?>
<form method="post" action="<?= e($formAction) ?>" class="admin-form" novalidate onsubmit="if(!this.checkValidity()){this.reportValidity();return false;}">
    <?= csrf_field() ?>
    <input type="hidden" name="act" value="<?= e($act) ?>">
    <label>Название
        <input name="name" required minlength="2" maxlength="100" value="<?= e($form['name']) ?>"><?= field_err($errors, 'name') ?>
    </label>
    <label>Бренд
        <select name="brand" required>
            <option value="">— выберите —</option>
            <?php foreach (BRANDS as $b): ?><option <?= $form['brand'] === $b ? 'selected' : '' ?>><?= e($b) ?></option><?php endforeach; ?>
        </select><?= field_err($errors, 'brand') ?>
    </label>
    <label>Категория
        <select name="category" required>
            <option value="">— выберите —</option>
            <?php foreach (CATEGORIES as $c): ?><option <?= $form['category'] === $c ? 'selected' : '' ?>><?= e($c) ?></option><?php endforeach; ?>
        </select><?= field_err($errors, 'category') ?>
    </label>
    <div class="radio-row">Пол:
        <?php foreach (GENDERS as $k => $v): ?>
            <label><input type="radio" name="gender" value="<?= $k ?>" required <?= $form['gender'] === $k ? 'checked' : '' ?>> <?= $v ?></label>
        <?php endforeach; ?>
        <?= field_err($errors, 'gender') ?>
    </div>
    <label>Цена ($)
        <input type="number" name="price" required min="0.01" max="100000" step="0.01" value="<?= e($form['price']) ?>"><?= field_err($errors, 'price') ?>
    </label>
    <label>Ссылка на картинку (необязательно)
        <input type="url" name="image" value="<?= e($form['image']) ?>"><?= field_err($errors, 'image') ?>
    </label>
    <label>Описание
        <textarea name="description" rows="3" maxlength="1000"><?= e($form['description']) ?></textarea><?= field_err($errors, 'description') ?>
    </label>
    <button class="btn"><?= $act === 'add' ? 'Добавить товар' : 'Сохранить' ?></button>
</form>
