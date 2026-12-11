
import { useEffect, useState } from 'react'
import './TradeHistory.css'

function TradeHistory({ symbol, limit }) {
  const [trades, setTrades] = useState([])
  const [error, setError] = useState('')
  const [loading, setLoading] = useState(true)
  const [lastUpdated, setLastUpdated] = useState(null)

  useEffect(() => {
    let active = true

    const fetchTrades = async () => {
      try {
        const response = await fetch(
          `/api/symbols/${encodeURIComponent(symbol)}/trades`
        )

        const data = await response.json()

        if (!response.ok) {
          throw new Error(data.detail || 'Unable to fetch trade history')
        }

        if (!active) return

        const sortedTrades = [...(data.trades || [])].sort(
          (a, b) => new Date(b.executed_at) - new Date(a.executed_at)
        )

        setTrades(sortedTrades)
        setError('')
        setLastUpdated(new Date())
      } catch (err) {
        if (active) setError(err.message)
      } finally {
        if (active) setLoading(false)
      }
    }

    setLoading(true)
    fetchTrades()

    const intervalId = setInterval(fetchTrades, 2000)

    return () => {
      active = false
      clearInterval(intervalId)
    }
  }, [symbol])

  const displayedTrades = limit
    ? trades.slice(0, limit)
    : trades

  const money = (value) =>
    `₹${Number(value).toFixed(2)}`

  return (
    <section className="panel trade-history-panel">
      <div className="section-heading">
        <div>
          <div className="eyebrow">EXECUTION RECORDS</div>
          <h2>{limit ? 'Recent Executions' : 'Trade History'}</h2>
          <p className="panel-description">
            Executed market trades for {symbol}
          </p>
        </div>

        <span className="trade-count">
          {trades.length} trades
        </span>
      </div>

      {error ? (
        <div className="trade-empty-state">{error}</div>
      ) : loading ? (
        <div className="trade-empty-state">
          Loading trade history...
        </div>
      ) : displayedTrades.length === 0 ? (
        <div className="trade-empty-state">
          No executed trades yet.
          <span>Completed trades will appear here.</span>
        </div>
      ) : (
        <div className="table-wrap trade-table-wrap">
          <table>
            <thead>
              <tr>
                <th>TRADE ID</th>
                <th>TIME</th>
                <th>PRICE</th>
                <th>QUANTITY</th>
                <th>VALUE</th>
                <th>BUYER</th>
                <th>SELLER</th>
              </tr>
            </thead>

            <tbody>
              {displayedTrades.map((trade) => (
                <tr key={trade.trade_id}>
                  <td>#{trade.trade_id}</td>
                  <td>
                    {new Date(trade.executed_at).toLocaleString()}
                  </td>
                  <td className="trade-price">
                    {money(trade.price_rupees)}
                  </td>
                  <td>{trade.quantity}</td>
                  <td>
                    {money(trade.price_rupees * trade.quantity)}
                  </td>
                  <td>{trade.buyer_user_id}</td>
                  <td>{trade.seller_user_id}</td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      )}

      <p className="trade-history-footer">
        {lastUpdated
          ? `Last updated: ${lastUpdated.toLocaleTimeString()}`
          : 'Waiting for trade data...'}
        {' · '}Refreshes every 2 seconds
      </p>
    </section>
  )
}

export default TradeHistory
