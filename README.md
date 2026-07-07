# sharp_sting

C++ HTTP backend with `/auth/register` endpoint. Built with cpp-httplib, PostgreSQL, bcrypt.

## Requirements

- Windows with MSYS2 UCRT64
- PostgreSQL 15+

## Dependencies

Install via MSYS2 UCRT64:

```sh
pacman -S mingw-w64-ucrt-x86_64-{nettle,libpqxx,spdlog,cmake,ninja,gcc}
```

## Database

```sh
createdb sharp_sting
psql -d sharp_sting -f sql/init.sql
```

## Build

```sh
./build_ucrt64.sh
```

## Run

```sh
export DB_HOST=localhost
export DB_PORT=5432
export DB_NAME=sharp_sting
export DB_USER=postgres
export DB_PASSWORD=postgres
export SERVER_PORT=8080
./build/sharp_sting.exe
```

## API

### POST /auth/register

Register a new user.

**Request body:**

```json
{
  "username": "john",
  "email": "john@example.com",
  "password": "Str0ngPass",
  "role": "individual",
  "phone": "+71234567890",
  "company_name": "LLC Example",
  "inn": "1234567890",
  "metadata": { "key": "value" }
}
```

**Roles:** `individual`, `logistics_partner`, `business_account` (requires `company_name`)

### GET /health

Health check. Returns `{"status":"ok"}`.

## Environment

| Variable | Default | Description |
|---|---|---|
| `DB_HOST` | `localhost` | PostgreSQL host |
| `DB_PORT` | `5432` | PostgreSQL port |
| `DB_NAME` | `sharp_sting` | Database name |
| `DB_USER` | `postgres` | Database user |
| `DB_PASSWORD` | `postgres` | Database password |
| `SERVER_PORT` | `8080` | HTTP server port |
