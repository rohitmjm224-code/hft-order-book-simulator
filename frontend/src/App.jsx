import { useCallback, useEffect, useState } from 'react'
import './App.css'
import MarketChart from './MarketChart'
import OrderBook from './OrderBook'
import TradeHistory from './TradeHistory'
import OpenOrders from './OpenOrders'

const api = async (path, options = {}) => {
  const response = await fetch(`/api${path}`, {
    headers: { 'Content-Type': 'application/json' },
    ...options,
  })

  const data = await response.json().catch(() => ({}))

  if (!response.ok) {
    throw new Error(data.detail || data.message || `Request failed (${response.status})`)
  }

  return data
}

const money = (paise = 0) =>
  new Intl.NumberFormat('en-IN', {
    style: 'currency',
    currency: 'INR',
    maximumFractionDigits: 2,
  }).format(paise / 100)

function App() {
  const [userId, setUserId] = useState('trader_001')
  const [symbol, setSymbol] = useState('RELIANCE')
  const [account, setAccount] = useState(null)
  const [positions, setPositions] = useState([])
  const [orderSide, setOrderSide] = useState('BUY')
  const [orderPrice, setOrderPrice] = useState('100')
  const [orderQuantity, setOrderQuantity] = useState('1')
  const [inventoryPrice, setInventoryPrice] = useState('100')
  const [inventoryQuantity, setInventoryQuantity] = useState('10')
  const [loading, setLoading] = useState(false)
  const [message, setMessage] = useState(null)
  const [activeTab, setActiveTab] = useState('overview')

  useEffect(() => {
  const handleKeyDown = (event) => {
    const target = event.target

    // Don't trigger shortcuts while typing.
    if (
      target instanceof HTMLElement &&
      (
        target.isContentEditable ||
        ['INPUT', 'TEXTAREA', 'SELECT'].includes(target.tagName)
      )
    ) {
      return
    }

    if (event.ctrlKey || event.metaKey || event.altKey) return

    const key = event.key.toLowerCase()

    if (key === 'b') {
      setOrderSide('BUY')
    } else if (key === 's') {
      setOrderSide('SELL')
    }
  }

  window.addEventListener('keydown', handleKeyDown)

  return () => {
    window.removeEventListener('keydown', handleKeyDown)
  }
}, [])

  const notify = (type, text) => setMessage({ type, text })

  const refreshDashboard = useCallback(async (id = userId) => {
    const [accountData, portfolioData] = await Promise.all([
      api(`/users/${encodeURIComponent(id)}/account`),
      api(`/users/${encodeURIComponent(id)}/portfolio`),
    ])

    setAccount(accountData)
    setPositions(portfolioData.positions || [])
  }, [userId])

  const handleCreateUser = async (event) => {
    event.preventDefault()
    setLoading(true)
    setMessage(null)

    try {
      await api('/users', {
        method: 'POST',
        body: JSON.stringify({ user_id: userId }),
      })
      await refreshDashboard(userId)
      notify('success', `Account ${userId} created successfully.`)
    } catch (error) {
      notify('error', error.message)
    } finally {
      setLoading(false)
    }
  }

  const handleLoadAccount = async () => {
    setLoading(true)
    setMessage(null)

    try {
      await refreshDashboard(userId)
      notify('success', 'Account data refreshed.')
    } catch (error) {
      setAccount(null)
      setPositions([])
      notify('error', error.message)
    } finally {
      setLoading(false)
    }
  }

  const handleCreateSymbol = async (event) => {
    event.preventDefault()
    setLoading(true)
    setMessage(null)

    try {
      await api('/symbols', {
        method: 'POST',
        body: JSON.stringify({ symbol: symbol.trim().toUpperCase() }),
      })
      setSymbol(symbol.trim().toUpperCase())
      notify('success', `${symbol.trim().toUpperCase()} registered successfully.`)
    } catch (error) {
      notify('error', error.message)
    } finally {
      setLoading(false)
    }
  }

  const handleAddInventory = async (event) => {
    event.preventDefault()
    setLoading(true)
    setMessage(null)

    try {
      await api('/inventory', {
        method: 'POST',
        body: JSON.stringify({
          user_id: userId,
          symbol: symbol.trim().toUpperCase(),
          price_paise: Math.round(Number(inventoryPrice) * 100),
          quantity: Number(inventoryQuantity),
        }),
      })
      await refreshDashboard()
      notify('success', 'Initial inventory added successfully.')
    } catch (error) {
      notify('error', error.message)
    } finally {
      setLoading(false)
    }
  }

  const handleSubmitOrder = async (event) => {
    event.preventDefault()
    setLoading(true)
    setMessage(null)

    try {
      const result = await api('/orders', {
        method: 'POST',
        body: JSON.stringify({
          user_id: userId,
          symbol: symbol.trim().toUpperCase(),
          side: orderSide,
          price_paise: Math.round(Number(orderPrice) * 100),
          quantity: Number(orderQuantity),
        }),
      })

      await refreshDashboard()
      notify(
        'success',
        `Order #${result.order_id} submitted: ${result.side} ${result.quantity} ${result.symbol} at ${money(result.price_paise)}.`,
      )
    } catch (error) {
      notify('error', error.message)
    } finally {
      setLoading(false)
    }
  }

  const totalInvested = positions.reduce(
    (total, position) => total + position.invested_value_paise,
    0,
  )

  return (
    <main className="app-shell">
      <aside className="sidebar">
        <div className="brand">
          <div className="brand-mark">H</div>
          <div>
            <strong>HFT<span>LAB</span></strong>
            <small>TRADING SIMULATOR</small>
          </div>
        </div>

        <div className="sidebar-label">WORKSPACE</div>
        <nav className="nav-menu">
          <button
            className={activeTab === 'overview' ? 'nav-item active' : 'nav-item'}
            onClick={() => setActiveTab('overview')}
          >
            <span>▦</span> Overview
          </button>
          <button
            className={activeTab === 'trading' ? 'nav-item active' : 'nav-item'}
            onClick={() => setActiveTab('trading')}
          >
            <span>↗</span> Place orders
          </button>
          <button
            className={activeTab === 'portfolio' ? 'nav-item active' : 'nav-item'}
            onClick={() => setActiveTab('portfolio')}
          >
            <span>▤</span> Portfolio
          </button>
        </nav>

        <div className="sidebar-bottom">
          <div className="engine-status">
            <span className="status-dot" />
            <div>
              <strong>Engine connected</strong>
              <small>C++ matching engine</small>
            </div>
          </div>
          <p>EDUCATIONAL SIMULATOR · V1.0</p>
        </div>
      </aside>

      <section className="main-content">
        <header className="topbar">
          <div>
            <div className="eyebrow">PAPER TRADING ENVIRONMENT</div>
            <h1>
              {activeTab === 'overview' && 'Trading overview'}
              {activeTab === 'trading' && 'Order execution'}
              {activeTab === 'portfolio' && 'Your portfolio'}
            </h1>
          </div>
          <div className="topbar-right">
            <span className="market-status">
              <span className="status-dot" /> SIMULATION ONLINE
            </span>
            <div className="user-avatar">T</div>
          </div>
        </header>

        <div className="page-content">
          {message && (
            <div className={`notice ${message.type}`}>
              <span>{message.type === 'success' ? '✓' : '!'}</span>
              {message.text}
              <button onClick={() => setMessage(null)} aria-label="Dismiss">×</button>
            </div>
          )}

          <section className="setup-panel">
            <div className="section-heading">
              <div>
                <div className="eyebrow">SESSION CONFIGURATION</div>
                <h2>Trading account</h2>
              </div>
              <button className="button secondary small" onClick={handleLoadAccount} disabled={loading}>
                ↻ Refresh account
              </button>
            </div>

            <div className="setup-grid">
              <form onSubmit={handleCreateUser} className="setup-field">
                <label htmlFor="userId">USER ID</label>
                <div className="input-action">
                  <input
                    id="userId"
                    value={userId}
                    onChange={(event) => setUserId(event.target.value)}
                    placeholder="e.g. trader_001"
                    required
                  />
                  <button className="button secondary" disabled={loading}>Register</button>
                </div>
              </form>

              <form onSubmit={handleCreateSymbol} className="setup-field">
                <label htmlFor="symbol">TRADING SYMBOL</label>
                <div className="input-action">
                  <input
                    id="symbol"
                    value={symbol}
                    onChange={(event) => setSymbol(event.target.value.toUpperCase())}
                    placeholder="e.g. RELIANCE"
                    required
                  />
                  <button className="button secondary" disabled={loading}>Register</button>
                </div>
              </form>
            </div>
          </section>

          {activeTab === 'overview' && (
            <>
              <MarketChart
                symbol={symbol.trim().toUpperCase() || 'RELIANCE'}
              />

              <OrderBook
                symbol={symbol.trim().toUpperCase() || 'RELIANCE'}
              />

              <TradeHistory
                symbol={symbol.trim().toUpperCase() || 'RELIANCE'}
                limit={5}
              />

              <section className="stats-grid">
                <article className="stat-card">
                  <div className="stat-label">AVAILABLE CASH</div>
                  <div className="stat-value">{account ? money(account.available_cash_paise) : '—'}</div>
                  <div className="stat-foot">Ready to place orders</div>
                </article>
                <article className="stat-card">
                  <div className="stat-label">RESERVED CASH</div>
                  <div className="stat-value">{account ? money(account.reserved_cash_paise) : '—'}</div>
                  <div className="stat-foot">Locked for open buy orders</div>
                </article>
                <article className="stat-card">
                  <div className="stat-label">TOTAL CASH</div>
                  <div className="stat-value">{account ? money(account.total_cash_paise) : '—'}</div>
                  <div className="stat-foot">Available + reserved</div>
                </article>
                <article className="stat-card">
                  <div className="stat-label">INVESTED VALUE</div>
                  <div className="stat-value">{account ? money(totalInvested) : '—'}</div>
                  <div className="stat-foot">Portfolio cost basis</div>
                </article>
              </section>

              <div className="content-grid">
                <section className="panel portfolio-panel">
                  <div className="section-heading">
                    <div>
                      <div className="eyebrow">YOUR ASSETS</div>
                      <h2>Portfolio holdings</h2>
                    </div>
                    <button className="text-button" onClick={() => setActiveTab('portfolio')}>View all ↗</button>
                  </div>
                  <PortfolioTable positions={positions} />
                </section>

                <section className="panel quick-order-panel">
                  <div className="eyebrow">MARKET ACCESS</div>
                  <h2>Quick order</h2>
                  <p className="panel-description">Submit a limit order to the C++ matching engine.</p>
                  <OrderForm
                    symbol={symbol}
                    orderSide={orderSide}
                    setOrderSide={setOrderSide}
                    orderPrice={orderPrice}
                    setOrderPrice={setOrderPrice}
                    orderQuantity={orderQuantity}
                    setOrderQuantity={setOrderQuantity}
                    onSubmit={handleSubmitOrder}
                    loading={loading}
                  />
                </section>
              </div>

              <section className="panel inventory-panel">
                <div className="section-heading">
                  <div>
                    <div className="eyebrow">SIMULATION SETUP</div>
                    <h2>Add initial inventory</h2>
                  </div>
                </div>
                <p className="panel-description">
                  Seed a user's portfolio with shares purchased at the specified price.
                </p>
                <form className="inventory-form" onSubmit={handleAddInventory}>
                  <div className="field">
                    <label>PRICE (₹)</label>
                    <input type="number" min="0.01" step="0.01" value={inventoryPrice}
                      onChange={(event) => setInventoryPrice(event.target.value)} required />
                  </div>
                  <div className="field">
                    <label>QUANTITY</label>
                    <input type="number" min="1" step="1" value={inventoryQuantity}
                      onChange={(event) => setInventoryQuantity(event.target.value)} required />
                  </div>
                  <button className="button secondary inventory-button" disabled={loading}>
                    Add inventory
                  </button>
                </form>
              </section>
            </>
          )}

          {activeTab === 'trading' && (
            <section className="panel trading-page-panel">
              <div className="eyebrow">ORDER MANAGEMENT</div>
              <h2>Place a limit order</h2>
              <p className="panel-description">
                Orders are submitted to the in-memory C++ matching engine.
              </p>
              <div className="trading-form-wrap">
                <OrderForm
                  symbol={symbol}
                  orderSide={orderSide}
                  setOrderSide={setOrderSide}
                  orderPrice={orderPrice}
                  setOrderPrice={setOrderPrice}
                  orderQuantity={orderQuantity}
                  setOrderQuantity={setOrderQuantity}
                  onSubmit={handleSubmitOrder}
                  loading={loading}
                />
              </div>

              <OpenOrders
                userId={userId}
                api={api}
                money={money}
                onCancelled={async () => {
                  await refreshDashboard()
                  notify('success', 'Order cancelled successfully.')
              }}
            />

            </section>
          )}

          {activeTab === 'portfolio' && (
            <section className="panel portfolio-full-panel">
              <div className="section-heading">
                <div>
                  <div className="eyebrow">ACCOUNT POSITIONS</div>
                  <h2>Portfolio holdings</h2>
                </div>
                <button className="button secondary small" onClick={handleLoadAccount} disabled={loading}>
                  ↻ Refresh
                </button>
              </div>
              <PortfolioTable positions={positions} />
              <div className="portfolio-total">
                <span>Total invested value</span>
                <strong>{account ? money(totalInvested) : '—'}</strong>
              </div>
            </section>
          )}

          <footer className="footer">
            <span>HFT LAB · EDUCATIONAL ORDER BOOK SIMULATOR</span>
            <span>VIRTUAL FUNDS ONLY · NOT A LIVE EXCHANGE</span>
          </footer>
        </div>
      </section>
    </main>
  )
}

function OrderForm({
  symbol,
  orderSide,
  setOrderSide,
  orderPrice,
  setOrderPrice,
  orderQuantity,
  setOrderQuantity,
  onSubmit,
  loading,
}) {
  return (
    <form onSubmit={onSubmit} className="order-form">
      <div className="side-toggle">
        <button type="button" className={orderSide === 'BUY' ? 'buy selected' : 'buy'}
          onClick={() => setOrderSide('BUY')}>BUY</button>
        <button type="button" className={orderSide === 'SELL' ? 'sell selected' : 'sell'}
          onClick={() => setOrderSide('SELL')}>SELL</button>
      </div>

      <div className="order-symbol">
        <span>INSTRUMENT</span>
        <strong>{symbol || 'No symbol selected'}</strong>
      </div>

      <div className="field">
        <label>LIMIT PRICE (₹)</label>
        <input type="number" min="0.01" step="0.01" value={orderPrice}
          onChange={(event) => setOrderPrice(event.target.value)} required />
      </div>

      <div className="field">
        <label>QUANTITY</label>
        <input type="number" min="1" step="1" value={orderQuantity}
          onChange={(event) => setOrderQuantity(event.target.value)} required />
      </div>

      <button className={`button submit-order ${orderSide.toLowerCase()}`} disabled={loading || !symbol.trim()}>
        {loading ? 'Processing…' : `Submit ${orderSide} order`}
      </button>
    </form>
  )
}

function PortfolioTable({ positions }) {
  if (!positions.length) {
    return (
      <div className="empty-state">
        <div className="empty-icon">▤</div>
        <strong>No holdings yet</strong>
        <p>Register an account and add initial inventory to see your positions here.</p>
      </div>
    )
  }

  return (
    <div className="table-wrap">
      <table>
        <thead>
          <tr>
            <th>SYMBOL</th>
            <th>QUANTITY</th>
            <th>AVG. PRICE</th>
            <th>INVESTED VALUE</th>
            <th>REALIZED P&L</th>
          </tr>
        </thead>
        <tbody>
          {positions.map((position) => (
            <tr key={position.symbol}>
              <td><strong className="symbol-name">{position.symbol}</strong></td>
              <td>{position.quantity}</td>
              <td>{money(position.average_price_paise)}</td>
              <td>{money(position.invested_value_paise)}</td>
              <td className={position.realized_pnl_paise >= 0 ? 'positive' : 'negative'}>
                {money(position.realized_pnl_paise)}
              </td>
            </tr>
          ))}
        </tbody>
      </table>
    </div>
  )
}

export default App
