from flask import Flask, request, jsonify
from flask_cors import CORS
import sqlite3

app = Flask(__name__, static_folder="static")
CORS(app)

# SQLite DB
conn = sqlite3.connect("sensor.db", check_same_thread=False)
c = conn.cursor()
c.execute('CREATE TABLE IF NOT EXISTS sensor_data (temp REAL, hum REAL, timestamp TEXT)')
conn.commit()

# 上傳資料
@app.route("/api/sensor-data", methods=["POST"])
def upload():
    data = request.json
    c.execute("INSERT INTO sensor_data (temp, hum, timestamp) VALUES (?,?,?)",
              (data["temp"], data["hum"], data["timestamp"]))
    conn.commit()
    return jsonify({"status":"success"})

# 取得資料
@app.route("/api/sensor-data", methods=["GET"])
def get_data():
    c.execute("SELECT * FROM sensor_data ORDER BY rowid ASC")
    rows = c.fetchall()
    return jsonify([{"temp":r[0],"hum":r[1],"timestamp":r[2]} for r in rows])

# 前端頁面
@app.route("/")
def index():
    return app.send_static_file("index.html")

if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5000, debug=True)
