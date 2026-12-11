
from typing import Literal

from fastapi import FastAPI, HTTPException
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel, Field

from app.services.engine import engine, engine_lock
import trading_engine


app = FastAPI(
    title="HFT Order Book Simulator API",
    description="REST API for the educational C++ order matching simulator.",
    version="1.1.0",
)

app.add_middleware(
    CORSMiddleware,
    allow_origins=["http://localhost:5173"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)


# ---------- Request models ----------

class CreateUserRequest(BaseModel):
    user_id: str = Field(min_length=1, max_length=64)


class CreateSymbolRequest(BaseModel):
    symbol: str = Field(min_length=1, max_length=32)


class InventoryRequest(BaseModel):
    user_id: str = Field(min_length=1, max_length=64)
    symbol: str = Field(min_length=1, max_length=32)
    price_paise: int = Field(gt=0)
    quantity: int = Field(gt=0)


class OrderRequest(BaseModel):
    user_id: str = Field(min_length=1, max_length=64)
    symbol: str = Field(min_length=1, max_length=32)
    side: Literal["BUY", "SELL"]
    price_paise: int = Field(gt=0)
    quantity: int = Field(gt=0)


# ---------- Helpers ----------

def order_status_to_string(status):
    status_names = {
        trading_engine.OrderStatus.NEW: "NEW",
        trading_engine.OrderStatus.OPEN: "OPEN",
        trading_engine.OrderStatus.PARTIALLY_FILLED: "PARTIALLY_FILLED",
        trading_engine.OrderStatus.FILLED: "FILLED",
        trading_engine.OrderStatus.CANCELLED: "CANCELLED",
    }

    return status_names.get(status, "UNKNOWN")


# ---------- Health ----------

@app.get("/health")
def health_check():
    return {
        "status": "healthy",
        "service": "HFT Order Book Simulator",
    }


# ---------- Users ----------

@app.post("/users", status_code=201)
def create_user(request: CreateUserRequest):
    with engine_lock:
        try:
            engine.register_user(request.user_id)
        except (ValueError, RuntimeError) as exc:
            raise HTTPException(status_code=400, detail=str(exc)) from exc

    return {
        "message": "User registered successfully",
        "user_id": request.user_id,
    }


# ---------- Symbols ----------

@app.post("/symbols", status_code=201)
def create_symbol(request: CreateSymbolRequest):
    with engine_lock:
        try:
            engine.register_symbol(request.symbol)
        except (ValueError, RuntimeError) as exc:
            raise HTTPException(status_code=400, detail=str(exc)) from exc

    return {
        "message": "Symbol registered successfully",
        "symbol": request.symbol,
    }


# ---------- Account ----------

@app.get("/users/{user_id}/account")
def get_account(user_id: str):
    with engine_lock:
        if not engine.has_user(user_id):
            raise HTTPException(status_code=404, detail="User not found")

        account = engine.get_account(user_id)

        return {
            "user_id": account.user_id,
            "available_cash_paise": account.available_cash_paise,
            "reserved_cash_paise": account.reserved_cash_paise,
            "total_cash_paise": account.total_cash_paise,
            "available_cash_rupees": account.available_cash_paise / 100,
            "reserved_cash_rupees": account.reserved_cash_paise / 100,
            "total_cash_rupees": account.total_cash_paise / 100,
        }


# ---------- Portfolio ----------

@app.get("/users/{user_id}/portfolio")
def get_portfolio(user_id: str):
    with engine_lock:
        if not engine.has_user(user_id):
            raise HTTPException(status_code=404, detail="User not found")

        portfolio = engine.get_portfolio(user_id)
        positions = portfolio.get_all_positions()

        return {
            "user_id": portfolio.user_id,
            "positions": [
                {
                    "symbol": position.symbol,
                    "quantity": position.quantity,
                    "average_price_paise": position.average_price_paise,
                    "average_price_rupees": position.average_price_paise / 100,
                    "invested_value_paise": position.invested_value_paise,
                    "invested_value_rupees": position.invested_value_paise / 100,
                    "realized_pnl_paise": position.realized_pnl_paise,
                    "realized_pnl_rupees": position.realized_pnl_paise / 100,
                }
                for position in positions
            ],
        }


# ---------- Initial inventory ----------

@app.post("/inventory", status_code=201)
def seed_inventory(request: InventoryRequest):
    with engine_lock:
        if not engine.has_user(request.user_id):
            raise HTTPException(status_code=404, detail="User not found")

        if not engine.has_symbol(request.symbol):
            raise HTTPException(status_code=404, detail="Symbol not found")

        try:
            engine.seed_inventory(
                request.user_id,
                request.symbol,
                request.price_paise,
                request.quantity,
            )
        except (ValueError, RuntimeError) as exc:
            raise HTTPException(status_code=400, detail=str(exc)) from exc

    return {
        "message": "Initial inventory added successfully",
        "user_id": request.user_id,
        "symbol": request.symbol,
        "quantity": request.quantity,
        "price_paise": request.price_paise,
        "price_rupees": request.price_paise / 100,
    }


# ---------- Limit orders ----------

@app.post("/orders", status_code=201)
def submit_order(request: OrderRequest):
    with engine_lock:
        if not engine.has_user(request.user_id):
            raise HTTPException(status_code=404, detail="User not found")

        if not engine.has_symbol(request.symbol):
            raise HTTPException(status_code=404, detail="Symbol not found")

        side = (
            trading_engine.Side.BUY
            if request.side == "BUY"
            else trading_engine.Side.SELL
        )

        try:
            order_id = engine.submit_limit_order(
                request.user_id,
                request.symbol,
                side,
                request.price_paise,
                request.quantity,
            )
        except (ValueError, RuntimeError) as exc:
            raise HTTPException(status_code=400, detail=str(exc)) from exc

    return {
        "message": "Limit order submitted successfully",
        "order_id": order_id,
        "user_id": request.user_id,
        "symbol": request.symbol,
        "side": request.side,
        "price_paise": request.price_paise,
        "price_rupees": request.price_paise / 100,
        "quantity": request.quantity,
    }



# ---------- Cancel orders ----------

@app.delete("/orders/{order_id}")
def cancel_order(order_id: int, user_id: str):
    with engine_lock:
        if not engine.has_user(user_id):
            raise HTTPException(status_code=404, detail="User not found")

        try:
            cancelled = engine.cancel_order(order_id, user_id)
        except (ValueError, RuntimeError) as exc:
            raise HTTPException(status_code=400, detail=str(exc)) from exc

        if not cancelled:
            raise HTTPException(
                status_code=404,
                detail="Order not found or not cancellable"
            )

    return {
        "message": "Order cancelled successfully",
        "order_id": order_id,
        "user_id": user_id,
        "status": "CANCELLED",
    }



# ---------- Market depth ----------

@app.get("/symbols/{symbol}/order-book")
def get_order_book(symbol: str):
    with engine_lock:
        if not engine.has_symbol(symbol):
            raise HTTPException(status_code=404, detail="Symbol not found")

        try:
            bids = engine.get_market_depth(
                symbol,
                trading_engine.Side.BUY,
            )
            asks = engine.get_market_depth(
                symbol,
                trading_engine.Side.SELL,
            )
        except (ValueError, RuntimeError) as exc:
            raise HTTPException(status_code=400, detail=str(exc)) from exc

        return {
            "symbol": symbol,
            "bids": [
                {
                    "price_paise": level.price_paise,
                    "price_rupees": level.price_paise / 100,
                    "quantity": level.quantity,
                }
                for level in bids
            ],
            "asks": [
                {
                    "price_paise": level.price_paise,
                    "price_rupees": level.price_paise / 100,
                    "quantity": level.quantity,
                }
                for level in asks
            ],
        }


# ---------- Trade history ----------

@app.get("/symbols/{symbol}/trades")
def get_trade_history(symbol: str):
    with engine_lock:
        if not engine.has_symbol(symbol):
            raise HTTPException(status_code=404, detail="Symbol not found")

        try:
            trades = engine.get_trade_history(symbol)
        except (ValueError, RuntimeError) as exc:
            raise HTTPException(status_code=400, detail=str(exc)) from exc

        return {
            "symbol": symbol,
            "count": len(trades),
            "trades": [
                {
                    "trade_id": trade.trade_id,
                    "buy_order_id": trade.buy_order_id,
                    "sell_order_id": trade.sell_order_id,
                    "buyer_user_id": trade.buyer_user_id,
                    "seller_user_id": trade.seller_user_id,
                    "symbol": trade.symbol,
                    "price_paise": trade.price_paise,
                    "price_rupees": trade.price_paise / 100,
                    "quantity": trade.quantity,
                    "executed_at": trade.executed_at.isoformat(),
                }
                for trade in trades
            ],
        }

# ---------- Open orders ----------

@app.get("/users/{user_id}/orders")
def get_open_orders(user_id: str):
    with engine_lock:
        if not engine.has_user(user_id):
            raise HTTPException(status_code=404, detail="User not found")

        orders = engine.get_open_orders(user_id)

        return {
            "user_id": user_id,
            "count": len(orders),
            "orders": [
                {
                    "order_id": order.order_id,
                    "user_id": order.user_id,
                    "symbol": order.symbol,
                    "side": (
                        "BUY"
                        if order.side == trading_engine.Side.BUY
                        else "SELL"
                    ),
                    "price_paise": order.price_paise,
                    "price_rupees": order.price_paise / 100,
                    "remaining_quantity": order.remaining_quantity,
                    "status": order_status_to_string(order.status),
                }
                for order in orders
            ],
        }

# ---------- Order status ----------

@app.get("/orders/{order_id}/status")
def get_order_status(order_id: int):
    with engine_lock:
        try:
            status = engine.get_order_status(order_id)
        except (ValueError, RuntimeError) as exc:
            raise HTTPException(status_code=400, detail=str(exc)) from exc

        if status is None:
            raise HTTPException(status_code=404, detail="Order not found")

        return {
            "order_id": order_id,
            "status": order_status_to_string(status),
        }
