-- Schema for EOQ-based restaurant inventory system (compact version)

CREATE DATABASE IF NOT EXISTS inventory_eoq_db
  CHARACTER SET utf8mb4
  COLLATE utf8mb4_unicode_ci;

USE inventory_eoq_db;

-- 1. Security: roles, users, login audit

CREATE TABLE roles (
  id INT AUTO_INCREMENT PRIMARY KEY,
  name VARCHAR(50) NOT NULL UNIQUE,
  description VARCHAR(255)
) ENGINE=InnoDB;

CREATE TABLE users (
  id INT AUTO_INCREMENT PRIMARY KEY,
  username VARCHAR(50) NOT NULL UNIQUE,
  password_hash CHAR(64) NOT NULL,
  password_salt CHAR(32) NOT NULL,
  role_id INT NOT NULL,
  is_active TINYINT(1) NOT NULL DEFAULT 1,
  created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  last_login_at DATETIME NULL,
  CONSTRAINT fk_users_role FOREIGN KEY (role_id) REFERENCES roles(id)
) ENGINE=InnoDB;

CREATE TABLE login_audit (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  user_id INT NULL,
  login_time DATETIME NOT NULL,
  success TINYINT(1) NOT NULL,
  message VARCHAR(255),
  INDEX idx_login_audit_user_time (user_id, login_time),
  CONSTRAINT fk_login_audit_user FOREIGN KEY (user_id) REFERENCES users(id)
) ENGINE=InnoDB;

-- 2. Catalog tables

CREATE TABLE units (
  id INT AUTO_INCREMENT PRIMARY KEY,
  code VARCHAR(10) NOT NULL UNIQUE,
  description VARCHAR(100) NOT NULL,
  is_active TINYINT(1) NOT NULL DEFAULT 1
) ENGINE=InnoDB;

CREATE TABLE categories (
  id INT AUTO_INCREMENT PRIMARY KEY,
  name VARCHAR(100) NOT NULL UNIQUE,
  description VARCHAR(255),
  is_active TINYINT(1) NOT NULL DEFAULT 1
) ENGINE=InnoDB;

CREATE TABLE suppliers (
  id INT AUTO_INCREMENT PRIMARY KEY,
  name VARCHAR(150) NOT NULL,
  phone VARCHAR(50),
  email VARCHAR(150),
  address VARCHAR(255),
  is_active TINYINT(1) NOT NULL DEFAULT 1
) ENGINE=InnoDB;

-- 3. Products & inventory

CREATE TABLE products (
  id INT AUTO_INCREMENT PRIMARY KEY,
  name VARCHAR(150) NOT NULL,
  category_id INT NOT NULL,
  unit_id INT NOT NULL,
  lead_time_days INT NOT NULL,
  order_cost DECIMAL(10,2) NOT NULL,
  holding_cost DECIMAL(10,2) NOT NULL,
  shortage_cost DECIMAL(10,2) NULL,
  service_level FLOAT NOT NULL DEFAULT 0.95,
  is_active TINYINT(1) NOT NULL DEFAULT 1,
  CONSTRAINT fk_products_category FOREIGN KEY (category_id) REFERENCES categories(id),
  CONSTRAINT fk_products_unit FOREIGN KEY (unit_id) REFERENCES units(id)
) ENGINE=InnoDB;

CREATE TABLE product_suppliers (
  product_id INT NOT NULL,
  supplier_id INT NOT NULL,
  is_primary TINYINT(1) NOT NULL DEFAULT 0,
  supplier_sku VARCHAR(100),
  notes VARCHAR(255),
  PRIMARY KEY (product_id, supplier_id),
  CONSTRAINT fk_ps_product FOREIGN KEY (product_id) REFERENCES products(id),
  CONSTRAINT fk_ps_supplier FOREIGN KEY (supplier_id) REFERENCES suppliers(id)
) ENGINE=InnoDB;

CREATE TABLE inventory_levels (
  product_id INT PRIMARY KEY,
  current_stock DOUBLE NOT NULL DEFAULT 0,
  last_update DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  CONSTRAINT fk_inventory_levels_product FOREIGN KEY (product_id) REFERENCES products(id)
) ENGINE=InnoDB;

CREATE TABLE inventory_policies (
  id INT AUTO_INCREMENT PRIMARY KEY,
  product_id INT NOT NULL UNIQUE,
  demand_daily_mean DOUBLE NOT NULL,
  demand_daily_std DOUBLE NOT NULL,
  demand_annual DOUBLE NOT NULL,
  eoq_q DOUBLE NOT NULL,
  mu_lead_time DOUBLE NOT NULL,
  sigma_lead_time DOUBLE NOT NULL,
  z_value DOUBLE NOT NULL,
  safety_stock DOUBLE NOT NULL,
  reorder_point DOUBLE NOT NULL,
  last_updated DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  CONSTRAINT fk_inventory_policies_product FOREIGN KEY (product_id) REFERENCES products(id)
) ENGINE=InnoDB;

-- 4. Movements: sales & purchases

CREATE TABLE sales_history (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  product_id INT NOT NULL,
  sale_date DATE NOT NULL,
  quantity DOUBLE NOT NULL,
  CONSTRAINT fk_sales_product FOREIGN KEY (product_id) REFERENCES products(id),
  INDEX idx_sales_product_date (product_id, sale_date)
) ENGINE=InnoDB;

CREATE TABLE purchase_orders (
  id INT AUTO_INCREMENT PRIMARY KEY,
  supplier_id INT NOT NULL,
  order_date DATE NOT NULL,
  expected_date DATE,
  status ENUM('PENDIENTE','RECIBIDA','CANCELADA') NOT NULL DEFAULT 'PENDIENTE',
  total_amount DECIMAL(12,2) NOT NULL DEFAULT 0,
  CONSTRAINT fk_po_supplier FOREIGN KEY (supplier_id) REFERENCES suppliers(id)
) ENGINE=InnoDB;

CREATE TABLE purchase_order_items (
  id INT AUTO_INCREMENT PRIMARY KEY,
  purchase_order_id INT NOT NULL,
  product_id INT NOT NULL,
  quantity DOUBLE NOT NULL,
  unit_price DECIMAL(10,2) NOT NULL,
  CONSTRAINT fk_poi_po FOREIGN KEY (purchase_order_id) REFERENCES purchase_orders(id),
  CONSTRAINT fk_poi_product FOREIGN KEY (product_id) REFERENCES products(id)
) ENGINE=InnoDB;

CREATE TABLE inventory_audit (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  product_id INT NOT NULL,
  change_type ENUM('VENTA','COMPRA','AJUSTE') NOT NULL,
  quantity_change DOUBLE NOT NULL,
  old_stock DOUBLE NOT NULL,
  new_stock DOUBLE NOT NULL,
  change_date DATETIME NOT NULL,
  user_id INT NULL,
  notes VARCHAR(255),
  CONSTRAINT fk_audit_product FOREIGN KEY (product_id) REFERENCES products(id),
  CONSTRAINT fk_audit_user FOREIGN KEY (user_id) REFERENCES users(id),
  INDEX idx_audit_product_date (product_id, change_date)
) ENGINE=InnoDB;

-- 5. Seed data

INSERT INTO roles (name, description) VALUES
  ('ADMIN','Administrador del sistema'),
  ('OPERADOR','Operador de inventario'),
  ('LECTOR','Usuario de solo lectura')
ON DUPLICATE KEY UPDATE description = VALUES(description);

INSERT INTO units (code, description) VALUES
  ('KG','Kilogramo'),
  ('UN','Unidad'),
  ('L','Litro')
ON DUPLICATE KEY UPDATE description = VALUES(description);

INSERT INTO categories (name, description) VALUES
  ('Carnes','Productos cárnicos'),
  ('Bebidas','Bebidas frías y calientes'),
  ('Insumos de cocina','Otros insumos de cocina')
ON DUPLICATE KEY UPDATE description = VALUES(description);

-- 6. Functions, procedures, triggers (resumen)

DELIMITER $$

CREATE FUNCTION fn_hash_password(p_plain VARCHAR(255), p_salt CHAR(32))
RETURNS CHAR(64)
DETERMINISTIC
BEGIN
  RETURN UPPER(SHA2(CONCAT(p_plain, p_salt), 256));
END$$

CREATE PROCEDURE sp_create_user(
  IN p_username VARCHAR(50),
  IN p_plain_password VARCHAR(255),
  IN p_role_name VARCHAR(50)
)
BEGIN
  DECLARE v_salt CHAR(32);
  DECLARE v_role_id INT;

  SELECT id INTO v_role_id
  FROM roles
  WHERE name = p_role_name
  LIMIT 1;

  IF v_role_id IS NULL THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Rol no válido en sp_create_user';
  END IF;

  SET v_salt = REPLACE(UUID(), '-', '');
  SET v_salt = SUBSTRING(v_salt, 1, 32);

  INSERT INTO users (username, password_hash, password_salt, role_id, is_active, created_at, updated_at)
  VALUES (LOWER(p_username), fn_hash_password(p_plain_password, v_salt), v_salt, v_role_id, 1, NOW(), NOW());
END$$

CREATE PROCEDURE sp_login(
  IN p_username VARCHAR(50),
  IN p_plain_password VARCHAR(255),
  OUT p_user_id INT,
  OUT p_role_name VARCHAR(50),
  OUT p_message VARCHAR(255)
)
BEGIN
  DECLARE v_hash_db CHAR(64);
  DECLARE v_salt CHAR(32);
  DECLARE v_role_id INT;
  DECLARE v_found INT DEFAULT 0;

  SET p_user_id = -1;
  SET p_role_name = NULL;
  SET p_message = '';

  SELECT id, password_hash, password_salt, role_id
    INTO p_user_id, v_hash_db, v_salt, v_role_id
  FROM users
  WHERE username = LOWER(p_username) AND is_active = 1
  LIMIT 1;

  SET v_found = ROW_COUNT();

  IF v_found = 0 THEN
    SET p_user_id = -1;
    SET p_role_name = NULL;
    SET p_message = 'Usuario no encontrado o inactivo';

    INSERT INTO login_audit(user_id, login_time, success, message)
    VALUES (NULL, NOW(), 0, CONCAT('Usuario no encontrado: ', p_username));
  ELSE
    IF v_hash_db = fn_hash_password(p_plain_password, v_salt) THEN
      SELECT name INTO p_role_name FROM roles WHERE id = v_role_id;
      SET p_message = 'Login correcto';

      UPDATE users SET last_login_at = NOW() WHERE id = p_user_id;

      INSERT INTO login_audit(user_id, login_time, success, message)
      VALUES (p_user_id, NOW(), 1, 'Login correcto');
    ELSE
      SET p_user_id = -1;
      SET p_role_name = NULL;
      SET p_message = 'Password incorrecto';

      INSERT INTO login_audit(user_id, login_time, success, message)
      VALUES (NULL, NOW(), 0, CONCAT('Password incorrecto para usuario: ', p_username));
    END IF;
  END IF;
END$$

CREATE PROCEDURE sp_recalculate_inventory_policies(
  IN p_days_window INT
)
BEGIN
  DECLARE done INT DEFAULT 0;
  DECLARE v_product_id INT;
  DECLARE v_lead_time INT;
  DECLARE v_order_cost DECIMAL(10,2);
  DECLARE v_holding_cost DECIMAL(10,2);
  DECLARE v_service_level FLOAT;
  DECLARE v_d DOUBLE;
  DECLARE v_sigma_d DOUBLE;
  DECLARE v_D_annual DOUBLE;
  DECLARE v_mu_L DOUBLE;
  DECLARE v_sigma_L DOUBLE;
  DECLARE v_z DOUBLE;
  DECLARE v_Q DOUBLE;
  DECLARE v_SS DOUBLE;
  DECLARE v_R DOUBLE;
  DECLARE v_days INT;

  DECLARE cur CURSOR FOR
    SELECT id, lead_time_days, order_cost, holding_cost, service_level
    FROM products
    WHERE is_active = 1;

  DECLARE CONTINUE HANDLER FOR NOT FOUND SET done = 1;

  SET v_days = IFNULL(p_days_window, 90);

  OPEN cur;
  read_loop: LOOP
    FETCH cur INTO v_product_id, v_lead_time, v_order_cost, v_holding_cost, v_service_level;
    IF done = 1 THEN
      LEAVE read_loop;
    END IF;

    SELECT IFNULL(AVG(quantity),0), IFNULL(STDDEV_POP(quantity),0)
      INTO v_d, v_sigma_d
    FROM sales_history
    WHERE product_id = v_product_id
      AND sale_date >= DATE_SUB(CURDATE(), INTERVAL v_days DAY);

    IF v_d = 0 THEN
      ITERATE read_loop;
    END IF;

    SET v_D_annual = v_d * 365;
    SET v_Q = SQRT((2 * v_D_annual * v_order_cost) / v_holding_cost);
    SET v_mu_L = v_d * v_lead_time;
    SET v_sigma_L = v_sigma_d * SQRT(v_lead_time);

    SET v_z = CASE
      WHEN v_service_level >= 0.999 THEN 3.09
      WHEN v_service_level >= 0.99 THEN 2.33
      WHEN v_service_level >= 0.975 THEN 1.96
      WHEN v_service_level >= 0.95 THEN 1.645
      WHEN v_service_level >= 0.90 THEN 1.28
      ELSE 1.00
    END;

    SET v_SS = v_z * v_sigma_L;
    SET v_R = v_mu_L + v_SS;

    INSERT INTO inventory_policies (
      product_id, demand_daily_mean, demand_daily_std, demand_annual,
      eoq_q, mu_lead_time, sigma_lead_time, z_value, safety_stock, reorder_point, last_updated
    ) VALUES (
      v_product_id, v_d, v_sigma_d, v_D_annual,
      v_Q, v_mu_L, v_sigma_L, v_z, v_SS, v_R, NOW()
    )
    ON DUPLICATE KEY UPDATE
      demand_daily_mean = VALUES(demand_daily_mean),
      demand_daily_std = VALUES(demand_daily_std),
      demand_annual = VALUES(demand_annual),
      eoq_q = VALUES(eoq_q),
      mu_lead_time = VALUES(mu_lead_time),
      sigma_lead_time = VALUES(sigma_lead_time),
      z_value = VALUES(z_value),
      safety_stock = VALUES(safety_stock),
      reorder_point = VALUES(reorder_point),
      last_updated = VALUES(last_updated);
  END LOOP;
  CLOSE cur;
END$$

CREATE TRIGGER trg_sales_after_insert
AFTER INSERT ON sales_history
FOR EACH ROW
BEGIN
  DECLARE v_old_stock DOUBLE;
  DECLARE v_new_stock DOUBLE;

  SELECT current_stock INTO v_old_stock
  FROM inventory_levels
  WHERE product_id = NEW.product_id
  FOR UPDATE;

  IF v_old_stock IS NULL THEN
    SET v_old_stock = 0;
  END IF;

  SET v_new_stock = v_old_stock - NEW.quantity;

  IF v_new_stock < 0 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'Stock negativo no permitido en venta';
  END IF;

  UPDATE inventory_levels
  SET current_stock = v_new_stock, last_update = NOW()
  WHERE product_id = NEW.product_id;

  INSERT INTO inventory_audit(
    product_id, change_type, quantity_change, old_stock, new_stock, change_date, user_id, notes
  ) VALUES (
    NEW.product_id, 'VENTA', -NEW.quantity, v_old_stock, v_new_stock, NOW(), NULL, 'Venta registrada'
  );
END$$

CREATE TRIGGER trg_po_status_after_update
AFTER UPDATE ON purchase_orders
FOR EACH ROW
BEGIN
  DECLARE done INT DEFAULT 0;
  DECLARE v_product_id INT;
  DECLARE v_qty DOUBLE;
  DECLARE v_old_stock DOUBLE;
  DECLARE v_new_stock DOUBLE;
  DECLARE cur CURSOR FOR
    SELECT product_id, quantity
    FROM purchase_order_items
    WHERE purchase_order_id = NEW.id;
  DECLARE CONTINUE HANDLER FOR NOT FOUND SET done = 1;

  IF OLD.status <> 'RECIBIDA' AND NEW.status = 'RECIBIDA' THEN
    OPEN cur;
    read_items: LOOP
      FETCH cur INTO v_product_id, v_qty;
      IF done = 1 THEN
        LEAVE read_items;
      END IF;

      SELECT current_stock INTO v_old_stock
      FROM inventory_levels
      WHERE product_id = v_product_id
      FOR UPDATE;

      IF v_old_stock IS NULL THEN
        SET v_old_stock = 0;
        INSERT INTO inventory_levels(product_id, current_stock, last_update)
        VALUES (v_product_id, 0, NOW())
        ON DUPLICATE KEY UPDATE current_stock = current_stock;
      END IF;

      SET v_new_stock = v_old_stock + v_qty;

      UPDATE inventory_levels
      SET current_stock = v_new_stock, last_update = NOW()
      WHERE product_id = v_product_id;

      INSERT INTO inventory_audit(
        product_id, change_type, quantity_change, old_stock, new_stock, change_date, user_id, notes
      ) VALUES (
        v_product_id, 'COMPRA', v_qty, v_old_stock, v_new_stock, NOW(), NULL, 'Orden de compra recibida'
      );
    END LOOP;
    CLOSE cur;
  END IF;
END$$

DELIMITER ;
