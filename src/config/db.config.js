// Database settings come from the environment (see .env.example), never from the code.
module.exports = {
  user: process.env.PGUSER || "postgres",
  host: process.env.PGHOST || "localhost",
  database: process.env.PGDATABASE || "home",
  password: process.env.PGPASSWORD,
  port: Number(process.env.PGPORT) || 5432,
};
