import threading

import trading_engine


# One in-memory C++ engine shared by all API requests.
engine = trading_engine.TradingService()

# The C++ service is not internally thread-safe.
engine_lock = threading.RLock()
