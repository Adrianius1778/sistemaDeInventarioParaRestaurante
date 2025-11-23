# Sistema de Inventario EOQ para Restaurante

Aplicación de escritorio escrita en **C++/Qt 6** con base de datos **MySQL**, que implementa un sistema de inventario para un restaurante apoyado en el **modelo EOQ probabilístico (política Q,R)**.

Este README resume la documentación de arquitectura basada en **ARC42** (el documento completo está en `docs/arc42-architecture.adoc`).

---

## 1. Introducción

El objetivo del sistema es:

- Gestionar el catálogo de productos de un restaurante.
- Registrar el historial de ventas.
- Calcular políticas de inventario (EOQ/Q,R, stock de seguridad, punto de reorden) usando un modelo probabilístico.
- Ofrecer una interfaz de escritorio amigable para usuarios no técnicos.

Principales stakeholders:

- **Usuario final**: administrador del restaurante / responsable de inventario.
- **Desarrollador/Mantenedor**: quien amplía o corrige el código C++/Qt y el esquema MySQL.
- **Docente/Evaluador**: revisa la calidad del diseño, normalización y aplicación del modelo EOQ.

---

## 2. Funcionalidades principales

- **Autenticación de usuarios** mediante login y roles.
- **Gestión de productos**:
  - Categorías, unidades de medida.
  - Parámetros relevantes para EOQ (costos K, h, p, nivel de servicio, lead time, etc.).
- **Historial de ventas**:
  - Registro de ventas por producto y fecha.
- **Políticas de inventario EOQ**:
  - Cálculo de Q, R, stock de seguridad, demanda media, desviaciones, etc.
  - Recalculo en función de una ventana de días sobre el historial de ventas.
- **Base de datos MySQL normalizada**:
  - Tablas para usuarios, roles, productos, ventas, inventario, políticas.
  - Procedimientos almacenados, funciones y triggers para asegurar integridad y encapsular la lógica de negocio.

---

## 3. Arquitectura (resumen ARC42)

### 3.1 Contexto técnico

- Cliente: aplicación de escritorio en **C++/Qt 6 Widgets**.
- Servidor de BD: **MySQL** (p. ej. XAMPP/MySQL).
- Acceso a BD: **Qt SQL** usando el driver **QODBC** sobre un DSN del sistema llamado `inventory_eoq_dsn`.

### 3.2 Building Blocks (componentes principales)

- **UI (Qt Widgets)**
  - `LoginWindow`: formulario moderno de login (tarjeta centrada).
  - `MainWindow`: ventana principal con barra de menú y *dashboard* con tarjetas para las funciones clave.
  - `ProductsDialog`: CRUD de productos, usando `QSqlRelationalTableModel` para mostrar categorías y unidades.
  - `SalesHistoryDialog`: CRUD de historial de ventas, relacionando productos con ventas.
  - `PoliciesDialog`: vista de políticas EOQ, solo lectura, con botón para recalcular.

- **Infraestructura (cliente)**
  - `Database` (clase estática):
    - Inicializa la conexión ODBC con `Database::init(dsnName, user, password)`.
    - Expone `Database::connection()` para reutilizar la misma conexión en toda la app.

- **Persistencia (servidor MySQL)**
  - Script `schema.sql`:
    - Crea el esquema `inventory_eoq_db` con tablas normalizadas.
    - Define funciones para hash de contraseñas.
    - Define procedimientos almacenados: `sp_create_user`, `sp_login`, `sp_recalculate_inventory_policies`, etc.
    - Crea triggers para mantener inventario y auditoría.

### 3.3 Vista de comportamiento (ejemplos)

- **Inicio de sesión**
  1. La app crea `QApplication` y configura tema y fuente.
  2. Se inicia la conexión ODBC con `Database::init()` usando el DSN `inventory_eoq_dsn`.
  3. Se muestra `LoginWindow`.
  4. El usuario introduce usuario/contraseña; se llama al procedimiento `sp_login`.
  5. Si las credenciales son válidas, se obtiene `user_id` y `role_name` y se abre `MainWindow`.

- **Gestión de productos**
  1. Desde `MainWindow`, el usuario abre **Inventario → Productos** o la tarjeta "Productos".
  2. `ProductsDialog` carga los productos y sus relaciones con categorías y unidades.
  3. El usuario puede agregar, editar o eliminar productos.
  4. Al guardar, se ejecuta `submitAll()` sobre el modelo y se reflejan los cambios en MySQL.

- **Recalculo de políticas EOQ**
  1. Desde `MainWindow`, se abre "Políticas EOQ".
  2. El usuario selecciona una ventana de días y pulsa *Recalcular políticas*.
  3. `PoliciesDialog` llama a `sp_recalculate_inventory_policies`.
  4. El procedimiento en MySQL recalcula Q, R, stock de seguridad y otros parámetros en `inventory_policies`.
  5. El diálogo refresca la vista para mostrar los nuevos valores.

---

## 4. Requisitos previos

- **Sistema operativo**: Windows.
- **Qt**:
  - Qt 6 con módulos *Widgets* y *Sql*.
  - Compilador MinGW o MSVC (según tu instalación de Qt).
- **Herramientas de build**: CMake >= 3.16.
- **Base de datos**: MySQL (por ejemplo, XAMPP/MySQL).
- **ODBC**:
  - Driver ODBC para MySQL instalado.
  - DSN de sistema configurado: `inventory_eoq_dsn` apuntando a la BD `inventory_eoq_db`.

---

## 5. Instalación y puesta en marcha

1. **Clonar el repositorio**

   ```bash
   git clone &lt;url-del-repo&gt;
   cd sistemaDeInventarioParaUnRestaurante
   ```

2. **Crear la base de datos**

   - Inicia MySQL (por ejemplo desde XAMPP).
   - Ejecuta el script `schema.sql` en MySQL para crear el esquema `inventory_eoq_db` y todos los objetos.

3. **Configurar el DSN ODBC**

   - Abre el administrador de orígenes de datos ODBC (Windows).
   - Crea un DSN de sistema llamado **`inventory_eoq_dsn`**.
   - Configúralo para apuntar a tu servidor MySQL (host, puerto, BD `inventory_eoq_db`, usuario y contraseña).

4. **Abrir el proyecto en Qt Creator**

   - Abre `CMakeLists.txt` desde Qt Creator.
   - Configura el kit (Qt 6 + compilador).
   - Genera y compila el proyecto.

5. **Ejecutar la aplicación**

   - Desde Qt Creator, pulsa *Run*.
   - Verás la pantalla de login, luego la ventana principal con el dashboard.

---

## 6. Uso básico de la aplicación

- **Login**
  - Introduce usuario y contraseña existentes en la tabla de usuarios.
  - El procedimiento `sp_create_user` (definido en `schema.sql`) permite crear nuevos usuarios.

- **Productos**
  - Menú `Inventario → Productos` o tarjeta correspondiente.
  - Agrega/edita/elimina productos.
  - Usa categorías y unidades relacionadas.

- **Historial de ventas**
  - Menú `Inventario → Historial de ventas`.
  - Registra ventas por producto y fecha.

- **Políticas EOQ**
  - Menú `Inventario → Políticas EOQ`.
  - Ajusta la ventana de días y pulsa *Recalcular políticas*.
  - Observa los nuevos valores de Q, R, stock de seguridad, etc.

---

## 7. Estructura del proyecto

- `CMakeLists.txt` – configuración de build (CMake + Qt).
- `schema.sql` – definición completa del esquema MySQL, funciones, procedimientos y triggers.
- `src/`
  - `app_main.cpp` – punto de entrada de la aplicación (configura tema y conexión a BD, muestra login y ventana principal).
  - `Database.h/.cpp` – clase estática para gestionar la conexión `QSqlDatabase` vía ODBC.
  - `LoginWindow.*` – ventana de login.
  - `MainWindow.*` – ventana principal y dashboard.
  - `ProductsDialog.*` – diálogo de gestión de productos.
  - `SalesHistoryDialog.*` – diálogo de historial de ventas.
  - `PoliciesDialog.*` – diálogo de políticas de inventario EOQ.
- `docs/`
  - `arc42-architecture.adoc` – documentación completa de la arquitectura siguiendo ARC42.

---

## 8. Documentación ARC42 completa

Este README es un resumen. La documentación detallada de arquitectura (incluyendo todas las secciones ARC42: contexto, building blocks, vistas runtime, decisiones de diseño, riesgos, glosario, etc.) está en:

```text
docs/arc42-architecture.adoc
```

Puedes visualizarla como texto o convertirla a HTML/PDF usando [Asciidoctor](https://asciidoctor.org/).

Ejemplo para generar HTML:

```bash
asciidoctor docs/arc42-architecture.adoc
```

---

## 9. Licencia

Define aquí la licencia del proyecto (por ejemplo MIT, GPL, etc.) antes de publicar el repositorio.
