import { useCallback, useEffect, useState } from 'react'
import './OpenOrders.css'

export default function OpenOrders({ userId, api, money, onCancelled }) {
  const [orders, setOrders] = useState([])
  const [loading, setLoading] = useState(true)
  const [cancelling, setCancelling] = useState(null)
  const [error, setError] = useState('')

  const refresh = useCallback(async () => {
    try {
      const data = await api(`/users/${encodeURIComponent(userId)}/orders`)
      setOrders(data.orders || [])
      setError('')
    } catch (err) {
      setError(err.message)
    } finally {
      setLoading(false)
    }
  }, [api, userId])

  useEffect(() => {
    refresh()
    const timer = window.setInterval(refresh, 2000)
    return () => window.clearInterval(timer)
  }, [refresh])

  const cancelOrder = async (orderId) => {
    setCancelling(orderId)
    try {
      await api(`/orders/${orderId}?user_id=${encodeURIComponent(userId)}`, {
        method: 'DELETE',
      })
      await refresh()
      await onCancelled()
    } catch (err) {
      setError(err.message)
    } finally {
      setCancelling(null)
    }
  }

  return (
    <section className="panel open-orders-panel">
      <div className="section-heading">
        <div>
          <div className="eyebrow">ORDER MANAGEMENT</div>
          <h2>Open orders ({orders.length})</h2>
        </div>
        <button className="button secondary small" onClick={refresh}>↻ Refresh</button>
      </div>

      {error && <p className="open-orders-error">{error}</p>}

      {loading ? (
        <div className="open-orders-empty">Loading orders...</div>
      ) : orders.length === 0 ? (
        <div className="open-orders-empty">No open orders. Active orders will appear here.</div>
      ) : (
        <div className="open-orders-table-wrap">
          <table className="open-orders-table">
            <thead>
              <tr>
                <th>ID</th><th>SYMBOL</th><th>SIDE</th>
                <th>PRICE</th><th>REMAINING</th><th>STATUS</th><th>ACTION</th>
              </tr>
            </thead>
            <tbody>
              {orders.map(order => (
                <tr key={order.order_id}>
                  <td>#{order.order_id}</td>
                  <td>{order.symbol}</td>
                  <td><span className={`order-side ${order.side.toLowerCase()}`}>{order.side}</span></td>
                  <td>{money(order.price_paise)}</td>
                  <td>{order.remaining_quantity}</td>
                  <td>{order.status}</td>
                  <td>
                    <button
                      className="cancel-order-button"
                      disabled={cancelling !== null}
                      onClick={() => cancelOrder(order.order_id)}
                    >
                      {cancelling === order.order_id ? 'Cancelling...' : 'Cancel'}
                    </button>
                  </td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      )}
      <p className="open-orders-footnote">Automatically refreshes every 2 seconds.</p>
    </section>
  )
}
