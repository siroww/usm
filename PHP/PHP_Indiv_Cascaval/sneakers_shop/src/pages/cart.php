<?php
if (!$user) redirect('index.php?page=login');
$st = db()->prepare('SELECT c.id, c.size, c.qty, p.id AS pid, p.name, p.brand, p.price
    FROM cart c JOIN products p ON p.id = c.product_id WHERE c.user_id = ? ORDER BY c.id DESC');
$st->execute([$user['id']]);
$items = $st->fetchAll();
$total = 0;
?>
<h1>Корзина</h1>
<?php if (!$items): ?>
    <p class="muted">Корзина пуста. <a href="index.php?page=catalog">Перейти в каталог</a></p>
<?php else: ?>
<table>
    <tr><th>Товар</th><th>Размер</th><th>Кол-во</th><th>Цена</th><th>Сумма</th><th></th></tr>
    <?php foreach ($items as $i): $sum = $i['price'] * $i['qty']; $total += $sum; ?>
    <tr>
        <td><a href="index.php?page=product&id=<?= (int)$i['pid'] ?>"><?= e($i['brand'] . ' ' . $i['name']) ?></a></td>
        <td><?= (int)$i['size'] ?></td>
        <td><?= (int)$i['qty'] ?></td>
        <td><?= price($i['price']) ?></td>
        <td><?= price($sum) ?></td>
        <td>
            <form method="post" action="index.php?page=action">
                <?= csrf_field() ?>
                <input type="hidden" name="act" value="cart_remove">
                <input type="hidden" name="cart_id" value="<?= (int)$i['id'] ?>">
                <input type="hidden" name="back" value="index.php?page=cart">
                <button class="btn-small">Удалить</button>
            </form>
        </td>
    </tr>
    <?php endforeach; ?>
</table>
<p class="total">Итого: <?= price($total) ?></p>
<form method="post" action="index.php?page=action">
    <?= csrf_field() ?>
    <input type="hidden" name="act" value="cart_clear">
    <input type="hidden" name="back" value="index.php?page=cart">
    <button class="btn gray">Очистить корзину</button>
</form>
<?php endif; ?>
