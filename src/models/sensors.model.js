const pool = require('./db');

// Create the table on first start (does nothing if it already exists).
const createSensorDataTable = async () => {
    const query = `
        CREATE TABLE IF NOT EXISTS sensor_data (
            id SERIAL PRIMARY KEY,
            timestamp TIMESTAMPTZ DEFAULT NOW(),
            temperature NUMERIC,
            pressure NUMERIC,
            air_quality NUMERIC,
            light_intensity NUMERIC
        );
    `;
    try {
        await pool.query(query);
    } catch (err) {
        console.error('Could not create the sensor_data table:', err.message);
    }
};
createSensorDataTable();

const getAllSensorData = async () => {
    try {
      const result = await pool.query('SELECT * FROM sensor_data limit 5');
      return result.rows;
    } catch (err) {
      throw new Error(err);
    }
  };

  const getSensorDataById = async (id) => {
    try {
      const result = await pool.query('SELECT * FROM sensor_data WHERE id = $1', [id]);
      return result.rows[0];
    } catch (err) {
      throw new Error(err);
    }
  };

  const getSensorDataWithinRange = async (time) => {
    try {
        // Hours back from now, e.g. { timeStart: 0, timeEnd: 24 } = the last day.
        // Passed as query parameters, never pasted into the SQL text.
        const hoursStart = Number(time.timeStart);
        const hoursEnd = Number(time.timeEnd);
        if (!Number.isFinite(hoursStart) || !Number.isFinite(hoursEnd)) {
            throw new Error('timeStart and timeEnd must be numbers of hours');
        }
        const querySpecificTimeRange = `
            SELECT *
            FROM sensor_data
            WHERE timestamp BETWEEN NOW() - ($1::float8 * INTERVAL '1 hour') AND NOW() - ($2::float8 * INTERVAL '1 hour')
            ORDER BY timestamp;
        `;
        const result = await pool.query(querySpecificTimeRange, [hoursEnd, hoursStart]);
        return result.rows;
    
    } catch (err) {
      throw new Error(err);
    }
  };

  
    const createSensorData = async (data) => {
      const query = `
          INSERT INTO sensor_data (temperature, pressure, air_quality, light_intensity)
          VALUES ($1, $2, $3, $4) RETURNING *;`;
      const values = [data.temperature, data.pressure, data.airQuality, data.lightIntensity];
  
      try {
          const result = await pool.query(query, values);
          return result.rows[0];
      } catch (err) {
          throw new Error(err)
      }
  };
  
  const deleteSensorData = async (id) => {
    try {
      const query = 'DELETE FROM sensor_data WHERE id = $1 RETURNING *;';
      const result = await pool.query(query, [id]);
      return result.rows[0];
    } catch (err) {
        console.error('Error executing query', err.stack);
        throw new Error(err.message);
    }
  };


module.exports = {
    getAllSensorData,
    getSensorDataById,
    getSensorDataWithinRange,
    createSensorData,
    deleteSensorData
};



