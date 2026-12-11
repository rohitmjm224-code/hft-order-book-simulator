# HFT Order Book Simulator

A high-performance, educational **Limit Order Book and Trading Simulator** built using C++, Python, FastAPI, and React.

The project simulates how a simplified electronic stock exchange processes buy and sell orders using a C++ matching engine with **price-time priority**. Users can create virtual trading accounts, manage portfolios, submit limit orders, and observe trade execution and portfolio settlement through a web-based dashboard.

> **Note:** This is an educational paper-trading simulator. It does not connect to a real stock exchange, broker, or live market data feed. All funds and transactions are virtual.

---

## Table of Contents

- [Project Overview](#project-overview)
- [Key Features](#key-features)
- [Technology Stack](#technology-stack)
- [System Architecture](#system-architecture)
- [Project Structure](#project-structure)
- [Prerequisites](#prerequisites)
- [Installation and Setup](#installation-and-setup)
- [Running the Project](#running-the-project)
- [How to Use the Simulator](#how-to-use-the-simulator)
- [API Documentation](#api-documentation)
- [Example Trading Scenario](#example-trading-scenario)
- [Troubleshooting](#troubleshooting)
- [Limitations](#limitations)
- [Future Improvements](#future-improvements)
- [Author](#author)

---

## Project Overview

The HFT Order Book Simulator demonstrates the fundamental concepts behind electronic trading systems.

At its core is a C++ matching engine responsible for maintaining an order book and matching compatible buy and sell orders.

The engine follows the **Price-Time Priority** algorithm:

1. Price priority: Higher-priced buy orders and lower-priced sell orders receive priority.
2. Time priority: When multiple orders have the same price, the earliest submitted order receives priority.
3. Matching: A buy order can match a sell order when the buy limit price is greater than or equal to the sell limit price.
4. Execution: Compatible orders are matched, and the corresponding trade is recorded.
5. Settlement: The buyer receives shares, the seller receives cash, and both portfolios are updated.

The application combines a C++ trading engine with a Python backend and a React-based user interface.

## Key Features

### Trading Engine

- C++20-based order matching engine.
- Price-time priority matching.
- Limit BUY and SELL orders.
- Multiple price levels.
- FIFO order processing at the same price level.
- Partial and complete order execution.
- Order status tracking.
- Trade history management.

### Virtual Trading Accounts

- User registration.
- Initial virtual cash balance of ₹100,000 per account.
- Cash reservation for buy orders.
- Share reservation for sell orders.
- Virtual cash settlement after trade execution.

### Portfolio Management

- Stock holdings and quantities.
- Average purchase price.
- Invested value.
- Realized profit and loss.
- Account balance tracking.

### Backend API

- FastAPI-based REST API.
- Python integration with the C++ engine using pybind11.
- Account and portfolio endpoints.
- Order submission and market data endpoints.
- Interactive API documentation through Swagger UI.

### Frontend Dashboard

- React-based trading dashboard.
- Account overview.
- Portfolio information.
- Trading interface.
- Backend connectivity.

---

## Technology Stack

| Component              | Technology      |
| ---------------------- | --------------- |
| Matching Engine        | C++20           |
| Python-C++ Integration | pybind11        |
| Backend                | Python, FastAPI |
| API Server             | Uvicorn         |
| Frontend               | React           |
| Frontend Build Tool    | Vite            |
| Frontend Language      | JavaScript      |
| Styling                | CSS             |
| Version Control        | Git and GitHub  |

---

## System Architecture

The project follows a layered architecture.

```text
                 USER
                  |
                  v
          REACT FRONTEND
             (Vite)
                  |
                  | HTTP Requests
                  v
          FASTAPI BACKEND
              (Python)
                  |
                  | pybind11
                  v
          C++ TRADING ENGINE
                  |
          -------------------
          |        |        |
          v        v        v
       ORDER    ACCOUNT   PORTFOLIO
        BOOK   MANAGEMENT MANAGEMENT
          |
          v
      TRADE EXECUTION
          |
          v
     TRADE HISTORY
```

### Component Responsibilities

**1. C++ Trading Engine**

Handles order-book management, matching, execution, and trade processing.

**2. pybind11 Integration**

Exposes C++ classes and functions to Python.

**3. FastAPI Backend**

Provides REST endpoints for user registration, order submission, account information, portfolios, market depth, and trade history.

**4. React Frontend**

Provides the graphical interface through which users interact with the simulator.

---

## Project Structure

```text
hft-order-book-simulator/
│
├── engine/
│   ├── include/
│   │   ├── account.hpp
│   │   ├── order_book.hpp
│   │   ├── order_factory.hpp
│   │   ├── order_id_generator.hpp
│   │   ├── order.hpp
│   │   ├── portfolio.hpp
│   │   └── trading_service.hpp
│   │
│   ├── src/
│   │   ├── account.cpp
│   │   ├── order.cpp
│   │   ├── order_book.cpp
│   │   ├── order_factory.cpp
│   │   ├── order_id_generator.cpp
│   │   ├── portfolio.cpp
│   │   └── trading_service.cpp
│   │
│   └── tests/
│       └── C++ engine test files
│
├── backend/
│   ├── app/
│   │   ├── api/
│   │   ├── models/
│   │   ├── services/
│   │   │   └── engine.py
│   │   └── main.py
│   │
│   └── bindings.cpp
│
├── frontend/
│   ├── public/
│   ├── src/
│   │   ├── assets/
│   │   ├── App.jsx
│   │   ├── App.css
│   │   ├── index.css
│   │   └── main.jsx
│   │
│   ├── package.json
│   └── vite.config.js
│
├── setup.py
└── README.md
```

---

## Prerequisites

Install the following software before setting up the project.

| Software     | Recommended version               |
| ------------ | --------------------------------- |
| Git          | Latest stable version             |
| Python       | 3.14 (tested development version) |
| C++ Compiler | Clang or GCC with C++20 support   |
| Node.js      | 24.x (tested development version) |
| npm          | Compatible with installed Node.js |
| pip          | Latest version                    |

### macOS

Install Xcode Command Line Tools:

```bash
xcode-select --install
```

Check your installations:

```bash
git --version
python3 --version
clang++ --version
node --version
npm --version
```

The instructions below use macOS/Linux shell commands.

---

## Installation and Setup

### Step 1: Clone the Repository

```bash
git clone https://github.com/rohitmjm224-code/hft-order-book-simulator.git
```

Navigate to the project directory:

```bash
cd hft-order-book-simulator
```

### Step 2: Create a Python Virtual Environment

```bash
python3 -m venv .venv
```

Activate it:

```bash
source .venv/bin/activate
```

### Step 3: Install Python Dependencies

Upgrade pip:

```bash
python -m pip install --upgrade pip
```

Install the required packages:

```bash
python -m pip install fastapi uvicorn pybind11 setuptools
```

### Step 4: Build the C++ Trading Engine

The Python backend communicates with the C++ engine through pybind11.

From the root project directory, execute:

```bash
python setup.py build_ext --inplace
```

This command compiles the C++ source files and creates the Python extension module.

Verify that the module loads:

```bash
python -c "import trading_engine; print('C++ trading engine loaded successfully')"
```

Expected output:

```text
C++ trading engine loaded successfully
```

**Important:** This compilation step must be completed before starting the backend.

---

## Running the Project

The backend and frontend must run simultaneously in two separate terminals.

### Terminal 1: Start the Backend

Navigate to the project root:

```bash
cd hft-order-book-simulator
```

Activate the virtual environment:

```bash
source .venv/bin/activate
```

Start the FastAPI server:

```bash
PYTHONPATH=backend python -m uvicorn app.main:app --host 127.0.0.1 --port 8000
```

The backend will be available at:

```text
http://127.0.0.1:8000
```

Check backend health:

```text
http://127.0.0.1:8000/health
```

Expected response:

```json
{
  "status": "healthy",
  "service": "HFT Order Book Simulator"
}
```

Interactive API documentation:

```text
http://127.0.0.1:8000/docs
```

Keep this terminal running.

### Terminal 2: Start the Frontend

Open a second terminal window.

Navigate to the frontend directory:

```bash
cd hft-order-book-simulator/frontend
```

Install frontend dependencies:

```bash
npm install
```

Start the Vite development server:

```bash
npm run dev
```

The frontend will normally be available at:

```text
http://localhost:5173
```

Open this URL in your browser to access the simulator dashboard.

Keep this terminal running as well.

### Quick Start Summary

After completing the initial installation and C++ compilation, start the application using these two commands in separate terminals.

**Backend:**

```bash
cd hft-order-book-simulator
source .venv/bin/activate
PYTHONPATH=backend python -m uvicorn app.main:app --host 127.0.0.1 --port 8000
```

**Frontend:**

```bash
cd hft-order-book-simulator/frontend
npm run dev
```

Open:

```text
http://localhost:5173
```

---

## How to Use the Simulator

Follow these steps to demonstrate a complete trading cycle.

### Step 1: Register Users

Create two virtual trading accounts:

- Seller: `seller_test`
- Buyer: `buyer_test`

Each newly registered account starts with ₹100,000 in virtual cash.

### Step 2: Register a Trading Symbol

Register the following symbol:

```text
RELIANCE
```

### Step 3: Add Initial Inventory

Allocate shares to the seller:

| Parameter | Value       |
| --------- | ----------- |
| User ID   | seller_test |
| Symbol    | RELIANCE    |
| Price     | ₹100        |
| Quantity  | 10          |

The seller purchases 10 shares at ₹100 each.

### Step 4: Submit a SELL Order

The seller places a limit sell order:

| Parameter   | Value       |
| ----------- | ----------- |
| User ID     | seller_test |
| Symbol      | RELIANCE    |
| Side        | SELL        |
| Limit Price | ₹105        |
| Quantity    | 2           |

The sell order remains in the order book until a compatible buy order arrives.

### Step 5: Submit a BUY Order

The buyer submits:

| Parameter   | Value      |
| ----------- | ---------- |
| User ID     | buyer_test |
| Symbol      | RELIANCE   |
| Side        | BUY        |
| Limit Price | ₹105       |
| Quantity    | 2          |

Since the buyer's limit price matches the seller's asking price, the matching engine executes the trade.

### Step 6: Verify the Trade

The resulting trade should contain:

| Field           | Result      |
| --------------- | ----------- |
| Symbol          | RELIANCE    |
| Buyer           | buyer_test  |
| Seller          | seller_test |
| Execution Price | ₹105        |
| Quantity        | 2 shares    |

### Step 7: Verify Portfolio Settlement

**Buyer:**

- Receives 2 RELIANCE shares.
- Average purchase price: ₹105.
- Invested value: ₹210.
- Available cash: ₹99,790.

**Seller:**

- Remaining shares: 8.
- Average purchase price: ₹100.
- Invested value: ₹800.
- Realized profit: ₹10.
- Available cash: ₹99,210.

These results assume no transaction fees or taxes.

---

## API Documentation

The FastAPI backend exposes the following REST endpoints.

| Method | Endpoint                       | Description               |
| ------ | ------------------------------ | ------------------------- |
| GET    | `/health`                      | Check backend health      |
| POST   | `/users`                       | Register a user           |
| POST   | `/symbols`                     | Register a trading symbol |
| GET    | `/users/{user_id}/account`     | Retrieve account details  |
| GET    | `/users/{user_id}/portfolio`   | Retrieve portfolio        |
| POST   | `/inventory`                   | Add initial inventory     |
| POST   | `/orders`                      | Submit a limit order      |
| GET    | `/symbols/{symbol}/order-book` | Retrieve market depth     |
| GET    | `/symbols/{symbol}/trades`     | Retrieve executed trades  |
| GET    | `/orders/{order_id}/status`    | Retrieve order status     |

All endpoints can be explored through Swagger UI:

```text
http://127.0.0.1:8000/docs
```

---

## Troubleshooting

### 1. Python cannot import trading_engine

Possible reason: The C++ extension has not been built.

Solution:

From the project root, activate the virtual environment and run:

```bash
python setup.py build_ext --inplace
```

### 2. Address already in use: Port 8000

Possible reason: Another backend process is already running.

Solution:

Check which process is using port 8000:

```bash
lsof -i :8000
```

Stop the old process if appropriate, or use another port and update the frontend proxy configuration accordingly.

### 3. Address already in use: Port 5173

Possible reason: Another Vite development server is already running.

Solution:

Reuse the existing frontend server or stop the old process before starting another one.

### 4. Frontend cannot connect to the backend

Check the following:

- The FastAPI backend is running.
- The backend is listening on port 8000.
- The frontend Vite proxy is configured correctly.
- The browser can access `http://127.0.0.1:8000/health`.

### 5. Python package installation errors

Make sure the virtual environment is activated:

```bash
source .venv/bin/activate
```

Then install the dependencies again.

---

## Limitations

- This is an educational trading simulator, not a production exchange.
- The application does not connect to real financial markets.
- All account balances and transactions are virtual.
- Trading state is stored in memory by the C++ engine.
- Restarting the backend resets the current trading session.
- The simulator does not currently provide a persistent trading database.
- Real exchange latency, networking, risk controls, and production-grade concurrency are outside the current implementation scope.

---

## Future Improvements

Potential improvements include:

- Persistent database integration.
- Real-time market data visualization.
- WebSocket-based order-book updates.
- Order cancellation and modification through the API.
- Advanced order types such as market and stop-loss orders.
- Transaction fees and brokerage simulation.
- More extensive performance benchmarking.
- Advanced risk management and account controls.
- Deployment using Docker.

---

## Author

**Rohit Murmu**

GitHub: [https://github.com/rohitmjm224-code](https://github.com/rohitmjm224-code)

**Project:** HFT Order Book Simulator

---

## License

This project is developed for educational and hackathon purposes. Add an explicit open-source license if you intend to grant others permission to reuse, modify, or distribute the code.

---

**Thank you for exploring the HFT Order Book Simulator!**
