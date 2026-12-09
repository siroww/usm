<?php /** Таблица товаров с сортировкой по заголовкам. Использует $rows. */ ?>
<table>
    <tr>
        <th><?= sort_link('id', 'ID') ?></th>
        <th><?= sort_link('name', 'Название') ?></th>
        <th><?= sort_link('brand', 'Бренд') ?></th>
        <th><?= sort_link('category', 'Категория') ?></th>
        <th><?= sort_link('gender', 'Пол') ?></th>
        <th><?= sort_link('price', 'Цена') ?></th>
        <th><?= sort_link('created_at', 'Добавлен') ?></th>
        <th>Действия</th>
    </tr>
    <?php foreach ($rows as $r): ?>
    <tr>
        <td><?= (int)$r['id'] ?></td>
        <td><?= e($r['name']) ?></td>
        <td><?= e($r['brand']) ?></td>
        <td><?= e($r['category']) ?></td>
        <td><?= e(GENDERS[$r['gender']]) ?></td>
        <td><?= price($r['price']) ?></td>
        <td><?= e($r['created_at']) ?></td>
        <td class="actions">
            <a class="btn-small" href="admin.php?page=edit_product&id=<?= (int)$r['id'] ?>">Изменить</a>
            <form method="post" action="admin.php?page=products" onsubmit="return confirm('Удалить товар?')">
                <?= csrf_field() ?>
                <input type="hidden" name="act" value="delete">
                <input type="hidden" name="id" value="<?= (int)$r['id'] ?>">
                <button class="btn-small danger">Удалить</button>
            </form>
        </td>
    </tr>
    <?php endforeach; ?>
    <?php if (!$rows): ?><tr><td colspan="8" class="muted">Ничего не найдено</td></tr><?php endif; ?>
</table>
