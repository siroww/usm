<?php
/** Товары: форма добавления + таблица с поиском и сортировкой + редактирование/удаление. */
$errors = [];
$form = ['name' => '', 'brand' => '', 'category' => '', 'gender' => '', 'price' => '', 'description' => '', 'image' => ''];

if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    csrf_check();
    $act = $_POST['act'] ?? '';
    if ($act === 'add') {
        [$form, $errors] = validate_product($_POST);
        if (!$errors) {
            db()->prepare('INSERT INTO products (name, brand, category, gender, price, description, image) VALUES (?,?,?,?,?,?,?)')
                ->execute([$form['name'], $form['brand'], $form['category'], $form['gender'], $form['price'], $form['description'], $form['image']]);
            flash_set('Товар добавлен');
            redirect('admin.php?page=products');
        }
    } elseif ($act === 'delete') {
        db()->prepare('DELETE FROM products WHERE id = ?')->execute([(int)($_POST['id'] ?? 0)]);
        flash_set('Товар удалён');
        redirect('admin.php?page=products');
    }
}

$q = trim($_GET['q'] ?? '');
$sql = 'SELECT * FROM products';
$params = [];
if ($q !== '') {
    $sql .= ' WHERE name LIKE ? OR brand LIKE ? OR category LIKE ?';
    $params = ["%$q%", "%$q%", "%$q%"];
}
$sql .= order_by(['id', 'name', 'brand', 'category', 'gender', 'price', 'created_at'], 'id');
$st = db()->prepare($sql);
$st->execute($params);
$rows = $st->fetchAll();

$act = 'add';
$formAction = 'admin.php?page=products';
?>
<h1>Добавить товар</h1>
<?php include __DIR__ . '/../components/product_form.php'; ?>

<h1>Все товары в базе (<?= count($rows) ?>)</h1>
<form method="get" class="filters">
    <input type="hidden" name="page" value="products">
    <input name="q" placeholder="Поиск: название, бренд, категория" value="<?= e($q) ?>">
    <button class="btn">Найти</button>
    <a class="btn gray" href="admin.php?page=products">Сброс</a>
</form>
<?php include __DIR__ . '/../components/table_products.php'; ?>
