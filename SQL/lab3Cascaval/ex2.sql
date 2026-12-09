-- Первая перегруженная функция принимает идентификатор сотрудника
CREATE OR REPLACE FUNCTION calc_bonus(p_emp_id INT)
RETURNS NUMERIC(12, 2) AS $$
DECLARE
    v_salary NUMERIC(12, 2); -- Найденная зарплата сотрудника
BEGIN
    SELECT salary INTO v_salary FROM employees WHERE id = p_emp_id; -- Получает зарплату по идентификатору
    RETURN COALESCE(v_salary * 0.10, 0); -- Возвращает 10% или ноль, если сотрудник не найден
END;
$$ LANGUAGE plpgsql;

-- Вторая версия принимает сумму зарплаты и размер процента
CREATE OR REPLACE FUNCTION calc_bonus(p_salary NUMERIC, p_percent NUMERIC)
RETURNS NUMERIC(12, 2) AS $$
BEGIN
    RETURN p_salary * (p_percent / 100.0); -- Переводит проценты в коэффициент
END;
$$ LANGUAGE plpgsql;

-- Первая версия подсчёта сотрудников получает номер отдела
CREATE OR REPLACE FUNCTION count_dept_employees(p_dept_id INT)
RETURNS INT AS $$
DECLARE
    v_cnt INT; -- Количество найденных сотрудников
BEGIN
    SELECT COUNT(*) INTO v_cnt FROM employees WHERE department_id = p_dept_id; -- Считает строки отдела
    RETURN v_cnt; -- Возвращает итоговое число
END;
$$ LANGUAGE plpgsql;

-- Вторая версия фильтрует сотрудников по названию отдела и минимальной зарплате
CREATE OR REPLACE FUNCTION count_dept_employees(p_dept_name VARCHAR, p_min_salary NUMERIC)
RETURNS INT AS $$
DECLARE
    v_cnt INT; -- Итоговое количество подходящих сотрудников
BEGIN
    SELECT COUNT(*) INTO v_cnt
    FROM employees e -- Источник данных о сотрудниках
    JOIN departments d ON e.department_id = d.id -- Связывает сотрудника с отделом
    WHERE d.name = p_dept_name AND e.salary >= p_min_salary; -- Применяет оба условия фильтра
    RETURN v_cnt; -- Возвращает число подходящих записей
END;
$$ LANGUAGE plpgsql;

-- Функция вычисляет стаж сотрудника в полных годах
CREATE OR REPLACE FUNCTION get_tenure_years(p_emp_id INT)
RETURNS INT AS $$
DECLARE
    v_hire_date DATE; -- Дата трудоустройства сотрудника
BEGIN
    SELECT hire_date INTO v_hire_date FROM employees WHERE id = p_emp_id; -- Находит дату по идентификатору
    IF v_hire_date IS NULL THEN
        RETURN 0; -- Для отсутствующей или неопределённой даты стаж равен нулю
    END IF;
    RETURN EXTRACT(YEAR FROM AGE(CURRENT_DATE, v_hire_date))::INT; -- Преобразует разницу дат в годовой стаж
END;
$$ LANGUAGE plpgsql;

-- Примеры вызова перегруженных функций
SELECT calc_bonus(1); -- Выбирает вариант с идентификатором сотрудника
SELECT calc_bonus(80000, 15); -- Выбирает вариант с зарплатой и процентом
SELECT count_dept_employees(2); -- Выбирает вариант с идентификатором отдела
SELECT count_dept_employees('IT', 60000); -- Выбирает вариант с названием отдела и зарплатой
SELECT get_tenure_years(1); -- Показывает стаж сотрудника с идентификатором 1