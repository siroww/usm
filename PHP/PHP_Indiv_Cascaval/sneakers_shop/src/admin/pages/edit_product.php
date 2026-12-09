<?php
$id = (int)($_GET['id'] ?? 0);
$st = db()->prepare('SELECT * FROM products WHERE id = ?');
$st->execute([$id]);
$form = $st->fetch();
if (!$form) { flash_set('Товар не найден', 'err'); redirect('admin.php?page=products'); }
$errors = [];

if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    csrf_check();
    [$form, $errors] = validate_product($_POST);
    if (!$errors) {
        db()->prepare('UPDATE products SET name=?, brand=?, category=?, gender=?, price=?, description=?, image=? WHERE id=?')
            ->execute([$form['name'], $form['brand'], $form['category'], $form['gender'], $form['price'], $form['description'], $form['image'], $id]);
        flash_set('Товар обновлён');
        redirect('admin.php?page=products');
    }
}
$act = 'edit';
$formAction = 'admin.php?page=edit_product&id=' . $id;
?>
<a href="admin.php?page=products">← К списку</a>
<h1>Редактирование товара #<?= $id ?></h1>
<?php include __DIR__ . '/../components/product_form.php'; ?>
