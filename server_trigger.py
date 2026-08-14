# server_trigger.py
from flask import Flask
import threading
import vision_stick1  # must be in same folder or on PYTHONPATH

app = Flask(__name__)

def background_process():
    try:
        vision_stick1.process_once()
    except Exception as e:
        print("Error in background processing:", e)

@app.route('/trigger', methods=['GET'])
def trigger():
    # start processing in a separate thread and return immediately
    threading.Thread(target=background_process, daemon=True).start()
    return "OK", 200

if __name__ == "__main__":
    # change port if you need; 5000 is default and used in earlier examples
    app.run(host='0.0.0.0', port=5000)
