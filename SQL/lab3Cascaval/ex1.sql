-- Таблица журнала изменений зарплат сотрудников
CREATE TABLE employee_audit (
    audit_id SERIAL PRIMARY KEY, -- Уникальный номер записи журнала
    employee_id INT, -- Идентификатор сотрудника
    action_type VARCHAR(10), -- Вид операции: INSERT, UPDATE или DELETE
    old_salary NUMERIC(12, 2), -- Предыдущая зарплата
    new_salary NUMERIC(12, 2), -- Новая зарплата
    changed_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP -- Время записи изменения
);

-- Триггерная функция для записи добавления сотрудника
CREATE OR REPLACE FUNCTION fn_audit_employee_insert()
RETURNS TRIGGER AS $$
BEGIN
    INSERT INTO employee_audit (employee_id, action_type, old_salary, new_salary)
    VALUES (NEW.id, 'INSERT', NULL, NEW.salary); -- До изменения зарплаты не было
    RETURN NEW; -- Разрешает выполнение вставки
END;
$$ LANGUAGE plpgsql;

-- Автоматический запуск функции после INSERT
CREATE TRIGGER trg_employee_after_insert
AFTER INSERT ON employees
FOR EACH ROW -- Обработка каждой добавленной строки
EXECUTE FUNCTION fn_audit_employee_insert();

-- Триггерная функция для записи изменения зарплаты
CREATE OR REPLACE FUNCTION fn_audit_employee_update()
RETURNS TRIGGER AS $$
BEGIN
    INSERT INTO employee_audit (employee_id, action_type, old_salary, new_salary)
    VALUES (NEW.id, 'UPDATE', OLD.salary, NEW.salary); -- Сохраняет старое и новое значения
    RETURN NEW; -- Разрешает выполнение обновления
END;
$$ LANGUAGE plpgsql;

-- Автоматический запуск функции после UPDATE
CREATE TRIGGER trg_employee_after_update
AFTER UPDATE ON employees
FOR EACH ROW -- Обработка каждой изменённой строки
EXECUTE FUNCTION fn_audit_employee_update();

-- Триггерная функция для записи удаления сотрудника
CREATE OR REPLACE FUNCTION fn_audit_employee_delete()
RETURNS TRIGGER AS $$
BEGIN
    INSERT INTO employee_audit (employee_id, action_type, old_salary, new_salary)
    VALUES (OLD.id, 'DELETE', OLD.salary, NULL); -- После удаления новая зарплата отсутствует
    RETURN OLD; -- Разрешает выполнение удаления
END;
$$ LANGUAGE plpgsql;

-- Автоматический запуск функции до DELETE
CREATE TRIGGER trg_employee_before_delete
BEFORE DELETE ON employees
FOR EACH ROW -- Обработка каждой удалённой строки
EXECUTE FUNCTION fn_audit_employee_delete();