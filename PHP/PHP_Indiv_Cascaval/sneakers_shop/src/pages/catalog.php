<?php
include __DIR__ . '/../components/product_card.php';
$liked = liked_ids($user);

$q = trim($_GET['q'] ?? '');
$brand = $_GET['brand'] ?? '';
$gender = $_GET['gender'] ?? '';
$min = $_GET['min'] ?? '';
$max = $_GET['max'] ?? '';
$sort = $_GET['sort'] ?? 'new';

$where = [];
$params = [];
if ($q !== '') { $where[] = '(name LIKE ? OR description LIKE ?)'; $params[] = "%$q%"; $params[] = "%$q%"; }
if (in_array($brand, BRANDS, true)) { $where[] = 'brand = ?'; $params[] = $brand; }
if (array_key_exists($gender, GENDERS)) { $where[] = 'gender = ?'; $params[] = $gender; }
if (is_numeric($min)) { $where[] = 'price >= ?'; $params[] = $min; }
if (is_numeric($max)) { $where[] = 'price <= ?'; $params[] = $max; }

$orders = ['new' => 'created_at DESC, id DESC', 'price_asc' => 'price ASC', 'price_desc' => 'price DESC', 'name' => 'name ASC'];
$orderSql = $orders[$sort] ?? $orders['new'];

$sql = 'SELECT * FROM products' . ($where ? ' WHERE ' . implode(' AND ', $where) : '') . " ORDER BY $orderSql";
$st = db()->prepare($sql);
$st->execute($params);
$products = $st->fetchAll();
?>
<h1>Каталог</h1>
<form method="get" class="filters">
    <input type="hidden" name="page" value="catalog">
    <input type="text" name="q" placeholder="Поиск по названию" value="<?= e($q) ?>">
    <select name="brand">
        <option value="">Все бренды</option>
        <?php foreach (BRANDS as $b): ?><option <?= $brand === $b ? 'selected' : '' ?>><?= e($b) ?></option><?php endforeach; ?>
    </select>
    <select name="gender">
        <option value="">Любой пол</option>
        <?php foreach (GENDERS as $k => $v): ?><option value="<?= $k ?>" <?= $gender === $k ? 'selected' : '' ?>><?= $v ?></option><?php endforeach; ?>
    </select>
    <input type="number" name="min" placeholder="Цена от" min="0" value="<?= e($min) ?>">
    <input type="number" name="max" placeholder="Цена до" min="0" value="<?= e($max) ?>">
    <?php include __DIR__ . '/../components/sort.php'; ?>
    <button class="btn">Найти</button>
    <a href="index.php?page=catalog" class="btn gray">Сброс</a>
</form>

<?php if (!$products): ?>
    <p class="muted">Ничего не найдено.</p>
<?php else: ?>
    <div class="grid"><?php foreach ($products as $p) render_card($p, $liked, (bool)$user); ?></div>
<?php endif; ?>
