<?php
$errors = [];
$d = ['username' => '', 'email' => ''];
if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    csrf_check();
    $in = $_POST;
    $in['role'] = 'user'; // роль с формы не принимаем
    [$d, $errors] = validate_user($in);
    if (($_POST['password2'] ?? '') !== $d['password']) $errors['password2'] = 'Пароли не совпадают';
    if (!$errors && user_exists($d['username'], $d['email'])) $errors['email'] = 'Ник или e-mail уже заняты';
    if (!$errors) {
        $st = db()->prepare('INSERT INTO users (username, email, password_hash, role) VALUES (?, ?, ?, "user")');
        $st->execute([$d['username'], $d['email'], password_hash($d['password'], PASSWORD_DEFAULT)]);
        session_regenerate_id(true);
        $_SESSION['user'] = ['id' => (int)db()->lastInsertId(), 'username' => $d['username']];
        flash_set('Регистрация прошла успешно!');
        redirect('index.php');
    }
}
?>
<div class="form-box">
    <h1>Регистрация</h1>
    <form method="post" novalidate onsubmit="return checkReg(this)">
        <?= csrf_field() ?>
        <label>Ник <input name="username" required pattern="[A-Za-z0-9_]{3,20}" value="<?= e($d['username']) ?>"><?= field_err($errors, 'username') ?></label>
        <label>E-mail <input type="email" name="email" required value="<?= e($d['email']) ?>"><?= field_err($errors, 'email') ?></label>
        <label>Пароль <input type="password" name="password" required minlength="6"><?= field_err($errors, 'password') ?></label>
        <label>Повтор пароля <input type="password" name="password2" required><?= field_err($errors, 'password2') ?></label>
        <button class="btn">Создать аккаунт</button>
    </form>
    <p>Уже есть аккаунт? <a href="index.php?page=login">Войти</a></p>
</div>
<script>
function checkReg(f) {
    if (!f.checkValidity()) { f.reportValidity(); return false; }
    if (f.password.value !== f.password2.value) { alert('Пароли не совпадают'); return false; }
    return true;
}
</script>
