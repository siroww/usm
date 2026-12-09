<?php
/** Пользователи: форма добавления (пользователь/админ) + таблица с поиском, сортировкой, изменением и удалением. */
$errors = [];
$form = ['username' => '', 'email' => '', 'role' => 'user'];

if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    csrf_check();
    $act = $_POST['act'] ?? '';
    if ($act === 'add') {
        [$form, $errors] = validate_user($_POST);
        if (!$errors && user_exists($form['username'], $form['email'])) $errors['email'] = 'Ник или e-mail уже заняты';
        if (!$errors) {
            db()->prepare('INSERT INTO users (username, email, password_hash, role) VALUES (?,?,?,?)')
                ->execute([$form['username'], $form['email'], password_hash($form['password'], PASSWORD_DEFAULT), $form['role']]);
            flash_set('Аккаунт создан');
            redirect('admin.php?page=users');
        }
    } elseif ($act === 'delete') {
        $id = (int)($_POST['id'] ?? 0);
        if ($id === $admin['id']) {
            flash_set('Нельзя удалить самого себя', 'err');
        } else {
            db()->prepare('DELETE FROM users WHERE id = ?')->execute([$id]);
            flash_set('Пользователь удалён');
        }
        redirect('admin.php?page=users');
    }
}

$q = trim($_GET['q'] ?? '');
$sql = 'SELECT id, username, email, role, created_at FROM users';
$params = [];
if ($q !== '') {
    $sql .= ' WHERE username LIKE ? OR email LIKE ?';
    $params = ["%$q%", "%$q%"];
}
$sql .= order_by(['id', 'username', 'email', 'role', 'created_at'], 'id');
$st = db()->prepare($sql);
$st->execute($params);
$rows = $st->fetchAll();
?>
<h1>Добавить пользователя / администратора</h1>
<form method="post" action="admin.php?page=users" class="admin-form" novalidate onsubmit="if(!this.checkValidity()){this.reportValidity();return false;}">
    <?= csrf_field() ?>
    <input type="hidden" name="act" value="add">
    <label>Ник <input name="username" required pattern="[A-Za-z0-9_]{3,20}" value="<?= e($form['username']) ?>"><?= field_err($errors, 'username') ?></label>
    <label>E-mail <input type="email" name="email" required value="<?= e($form['email']) ?>"><?= field_err($errors, 'email') ?></label>
    <label>Пароль <input type="password" name="password" required minlength="6"><?= field_err($errors, 'password') ?></label>
    <label>Роль
        <select name="role">
            <option value="user" <?= $form['role'] === 'user' ? 'selected' : '' ?>>Пользователь</option>
            <option value="admin" <?= $form['role'] === 'admin' ? 'selected' : '' ?>>Администратор</option>
        </select>
    </label>
    <button class="btn">Создать</button>
</form>

<h1>Все пользователи (<?= count($rows) ?>)</h1>
<form method="get" class="filters">
    <input type="hidden" name="page" value="users">
    <input name="q" placeholder="Поиск: ник или e-mail" value="<?= e($q) ?>">
    <button class="btn">Найти</button>
    <a class="btn gray" href="admin.php?page=users">Сброс</a>
</form>
<table>
    <tr>
        <th><?= sort_link('id', 'ID') ?></th>
        <th><?= sort_link('username', 'Ник') ?></th>
        <th><?= sort_link('email', 'E-mail') ?></th>
        <th><?= sort_link('role', 'Роль') ?></th>
        <th><?= sort_link('created_at', 'Создан') ?></th>
        <th>Действия</th>
    </tr>
    <?php foreach ($rows as $r): ?>
    <tr>
        <td><?= (int)$r['id'] ?></td>
        <td><?= e($r['username']) ?></td>
        <td><?= e($r['email']) ?></td>
        <td><?= $r['role'] === 'admin' ? 'Администратор' : 'Пользователь' ?></td>
        <td><?= e($r['created_at']) ?></td>
        <td class="actions">
            <a class="btn-small" href="admin.php?page=edit_user&id=<?= (int)$r['id'] ?>">Изменить</a>
            <?php if ((int)$r['id'] !== $admin['id']): ?>
            <form method="post" action="admin.php?page=users" onsubmit="return confirm('Удалить пользователя?')">
                <?= csrf_field() ?>
                <input type="hidden" name="act" value="delete">
                <input type="hidden" name="id" value="<?= (int)$r['id'] ?>">
                <button class="btn-small danger">Удалить</button>
            </form>
            <?php endif; ?>
        </td>
    </tr>
    <?php endforeach; ?>
</table>
