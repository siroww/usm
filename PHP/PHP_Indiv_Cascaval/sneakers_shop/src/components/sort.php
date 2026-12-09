<?php /** Выпадающий список сортировки (внутри GET-формы каталога). Переменная $sort задаётся в catalog.php */ ?>
<select name="sort">
    <option value="new" <?= $sort === 'new' ? 'selected' : '' ?>>Сначала новые</option>
    <option value="price_asc" <?= $sort === 'price_asc' ? 'selected' : '' ?>>Цена ↑</option>
    <option value="price_desc" <?= $sort === 'price_desc' ? 'selected' : '' ?>>Цена ↓</option>
    <option value="name" <?= $sort === 'name' ? 'selected' : '' ?>>По названию</option>
</select>
