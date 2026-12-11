
import { useEffect, useState } from 'react'
import './OrderBook.css'

function OrderBook({ symbol }) {
  const [orderBook, setOrderBook] = useState({
    bids: [],
    asks: [],
  })
  const [error, setError] = useState('')
  const [lastUpdated, setLastUpdated] = useState(null)

  useEffect(() => {
    let active = true

    const fetchOrderBook = async () => {
      try {
        const response = await fetch(
          `/api/symbols/${encodeURIComponent(symbol)}/order-book`
        )

        const data = await response.json()

        if (!response.ok) {
          throw new Error(data.detail || 'Unable to fetch order book')
        }

        if (!active) return

        const bids = [...(data.bids || [])].sort(
          (a, b) => b.price_paise - a.price_paise
        )

        const asks = [...(data.asks || [])].sort(
          (a, b) => a.price_paise - b.price_paise
        )

        setOrderBook({ bids, asks })
        setError('')
        setLastUpdated(new Date())
      } catch (err) {
        if (active) {
          setError(err.message)
        }
      }
    }

    fetchOrderBook()

    const intervalId = setInterval(fetchOrderBook, 1000)

    return () => {
      active = false
      clearInterval(intervalId)
    }
  }, [symbol])

  const { bids, asks } = orderBook

  const bestBid = bids.length ? bids[0].price_rupees : null
  const bestAsk = asks.length ? asks[0].price_rupees : null

  const spread =
    bestBid !== null && bestAsk !== null
      ? bestAsk - bestBid
      : null

  const maxQuantity = Math.max(
    1,
    ...bids.map((level) => level.quantity),
    ...asks.map((level) => level.quantity)
  )

  const formatPrice = (price) =>
    `₹${Number(price).toFixed(2)}`

  const renderLevels = (levels, type) => (
    levels.map((level, index) => (
      <div className={`order-book-row ${type}`} key={`${level.price_paise}-${index}`}>
        <span className="depth-bar-container">
          <span
            className="depth-bar"
            style={{
              width: `${(level.quantity / maxQuantity) * 100}%`,
            }}
          />
          <span className="depth-price">
            {formatPrice(level.price_rupees)}
          </span>
        </span>

        <span>{level.quantity}</span>
      </div>
    ))
  )

  return (
    <section className="panel order-book-panel">
      <div className="section-heading">
        <div>
          <h2>Market Depth</h2>
          <p className="panel-description">
            Live order book for {symbol}
          </p>
        </div>

        <span className="depth-live-indicator">
          <span className="live-dot" />
          1s refresh
        </span>
      </div>

      {error ? (
        <p className="order-book-message">{error}</p>
      ) : (
        <>
          <div className="depth-summary">
            <div>
              <span>Best Bid</span>
              <strong className="bid-text">
                {bestBid !== null ? formatPrice(bestBid) : '—'}
              </strong>
            </div>

            <div>
              <span>Spread</span>
              <strong>
                {spread !== null ? formatPrice(spread) : '—'}
              </strong>
            </div>

            <div>
              <span>Best Ask</span>
              <strong className="ask-text">
                {bestAsk !== null ? formatPrice(bestAsk) : '—'}
              </strong>
            </div>
          </div>

          <div className="depth-table">
            <div className="depth-table-header">
              <span>Price (INR)</span>
              <span>Quantity</span>
            </div>

            <div className="ask-levels">
              {asks.length ? (
                renderLevels(asks, 'ask')
              ) : (
                <p className="empty-depth">No sell orders</p>
              )}
            </div>

            <div className="depth-divider">
              <span>SELL / BUY</span>
            </div>

            <div className="bid-levels">
              {bids.length ? (
                renderLevels(bids, 'bid')
              ) : (
                <p className="empty-depth">No buy orders</p>
              )}
            </div>
          </div>

          <p className="depth-footer">
            {lastUpdated
              ? `Last updated: ${lastUpdated.toLocaleTimeString()}`
              : 'Waiting for order book data...'}
          </p>
        </>
      )}
    </section>
  )
}

export default OrderBook
