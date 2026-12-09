<?php
$id = (int)($_GET['id'] ?? 0);
$st = db()->prepare('SELECT id, username, email, role FROM users WHERE id = ?');
$st->execute([$id]);
$form = $st->fetch();
if (!$form) { flash_set('Пользователь не найден', 'err'); redirect('admin.php?page=users'); }
$errors = [];

if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    csrf_check();
    $in = $_POST;
    if ($id === $admin['id']) $in['role'] = 'admin'; // себя не разжалуем
    [$form, $errors] = validate_user($in, false);
    if (!$errors && user_exists($form['username'], $form['email'], $id)) $errors['email'] = 'Ник или e-mail уже заняты';
    if (!$errors) {
        if ($form['password'] !== '') {
            db()->prepare('UPDATE users SET username=?, email=?, role=?, password_hash=? WHERE id=?')
                ->execute([$form['username'], $form['email'], $form['role'], password_hash($form['password'], PASSWORD_DEFAULT), $id]);
        } else {
            db()->prepare('UPDATE users SET username=?, email=?, role=? WHERE id=?')
                ->execute([$form['username'], $form['email'], $form['role'], $id]);
        }
        flash_set('Данные обновлены');
        redirect('admin.php?page=users');
    }
}
?>
<a href="admin.php?page=users">← К списку</a>
<h1>Редактирование пользователя #<?= $id ?></h1>
<form method="post" class="admin-form" novalidate onsubmit="if(!this.checkValidity()){this.reportValidity();return false;}">
    <?= csrf_field() ?>
    <label>Ник <input name="username" required pattern="[A-Za-z0-9_]{3,20}" value="<?= e($form['username']) ?>"><?= field_err($errors, 'username') ?></label>
    <label>E-mail <input type="email" name="email" required value="<?= e($form['email']) ?>"><?= field_err($errors, 'email') ?></label>
    <label>Новый пароль (оставьте пустым, чтобы не менять) <input type="password" name="password" minlength="6"><?= field_err($errors, 'password') ?></label>
    <label>Роль
        <select name="role" <?= $id === $admin['id'] ? 'disabled' : '' ?>>
            <option value="user" <?= $form['role'] === 'user' ? 'selected' : '' ?>>Пользователь</option>
            <option value="admin" <?= $form['role'] === 'admin' ? 'selected' : '' ?>>Администратор</option>
        </select>
    </label>
    <button class="btn">Сохранить</button>
</form>
