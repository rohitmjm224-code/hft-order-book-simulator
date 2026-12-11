
import { useEffect, useRef, useState } from 'react'
import {
  createChart,
  LineSeries,
  CandlestickSeries,
} from 'lightweight-charts'
import './MarketChart.css'

function MarketChart({ symbol = 'RELIANCE' }) {
  const chartContainerRef = useRef(null)
  const chartRef = useRef(null)
  const seriesRef = useRef(null)
  const priceRef = useRef(105)
  const candleRef = useRef(null)
  const lastTimeRef = useRef(null)

  const [chartType, setChartType] = useState('candlestick')
  const [currentPrice, setCurrentPrice] = useState(105)
  const [priceChange, setPriceChange] = useState(0)

  useEffect(() => {
    if (!chartContainerRef.current) return

    const chart = createChart(chartContainerRef.current, {
      width: chartContainerRef.current.clientWidth,
      height: 340,
      layout: {
        background: { color: '#111827' },
        textColor: '#94a3b8',
        fontFamily: 'Inter, sans-serif',
      },
      grid: {
        vertLines: { color: '#1f2937' },
        horzLines: { color: '#1f2937' },
      },
      rightPriceScale: {
        borderColor: '#374151',
      },
      timeScale: {
        borderColor: '#374151',
        timeVisible: true,
        secondsVisible: false,
      },
      crosshair: {
        mode: 1,
      },
    })

    chartRef.current = chart

    const now = Math.floor(Date.now() / 1000)
    const currentMinute = Math.floor(now / 60) * 60
    const candleData = []
    const lineData = []

    let previousClose = 105

    for (let i = 59; i >= 0; i--) {
      const time = currentMinute - i * 60
      const open = previousClose
      const movement = (Math.random() - 0.48) * 1.2
      const close = Math.max(1, open + movement)

      const high = Math.max(open, close) + Math.random() * 0.5
      const low = Math.max(
        0.01,
        Math.min(open, close) - Math.random() * 0.5,
      )

      candleData.push({
        time,
        open,
        high,
        low,
        close,
      })

      lineData.push({
        time,
        value: close,
      })

      previousClose = close
    }

    priceRef.current = previousClose
    lastTimeRef.current = currentMinute

    const initialChange = ((previousClose - 105) / 105) * 100
    setCurrentPrice(previousClose)
    setPriceChange(initialChange)

    const series =
      chartType === 'candlestick'
        ? chart.addSeries(CandlestickSeries, {
            upColor: '#22c55e',
            downColor: '#ef4444',
            borderUpColor: '#22c55e',
            borderDownColor: '#ef4444',
            wickUpColor: '#22c55e',
            wickDownColor: '#ef4444',
          })
        : chart.addSeries(LineSeries, {
            color: '#22c55e',
            lineWidth: 2,
            crosshairMarkerVisible: true,
            priceLineVisible: true,
          })

    seriesRef.current = series

    if (chartType === 'candlestick') {
      series.setData(candleData)
    } else {
      series.setData(lineData)
    }

    chart.timeScale().fitContent()

    const resizeObserver = new ResizeObserver((entries) => {
      if (!entries.length) return

      chart.applyOptions({
        width: entries[0].contentRect.width,
      })
    })

    resizeObserver.observe(chartContainerRef.current)

    const interval = setInterval(() => {
      const previousPrice = priceRef.current
      const movement = (Math.random() - 0.49) * 0.8
      const nextPrice = Math.max(1, previousPrice + movement)

      const time = lastTimeRef.current + 60

      const candle = {
        time,
        open: previousPrice,
        high: Math.max(previousPrice, nextPrice) + Math.random() * 0.15,
        low: Math.max(
          0.01,
          Math.min(previousPrice, nextPrice) - Math.random() * 0.15,
        ),
        close: nextPrice,
      }

      priceRef.current = nextPrice
      lastTimeRef.current = time
      candleRef.current = candle

      if (chartType === 'candlestick') {
        series.update(candle)
      } else {
        series.update({
          time,
          value: nextPrice,
        })
      }

      setCurrentPrice(nextPrice)
      setPriceChange(((nextPrice - 105) / 105) * 100)
    }, 1500)

    return () => {
      clearInterval(interval)
      resizeObserver.disconnect()
      chart.remove()
      chartRef.current = null
      seriesRef.current = null
    }
  }, [chartType])

  const formattedPrice = currentPrice.toFixed(2)
  const isPositive = priceChange >= 0

  return (
    <section className="market-chart-panel">
      <div className="market-chart-header">
        <div>
          <div className="eyebrow">MARKET OVERVIEW</div>
          <h2>{symbol} Price Chart</h2>
          <span className="simulated-label">
            <span className="status-dot" />
            SIMULATED DATA
          </span>
        </div>

        <div className="chart-price-info">
          <strong>₹{formattedPrice}</strong>
          <span className={isPositive ? 'positive' : 'negative'}>
            {isPositive ? '+' : ''}
            {priceChange.toFixed(2)}%
          </span>
        </div>
      </div>

      <div className="chart-toolbar">
        <div className="chart-type-switch">
          <button
            className={chartType === 'line' ? 'selected' : ''}
            onClick={() => setChartType('line')}
            type="button"
          >
            Line
          </button>

          <button
            className={chartType === 'candlestick' ? 'selected' : ''}
            onClick={() => setChartType('candlestick')}
            type="button"
          >
            Candlestick
          </button>
        </div>

        <span className="chart-interval">1m · Simulated</span>
      </div>

      <div
        ref={chartContainerRef}
        className="market-chart-container"
      />

      <div className="chart-footer">
        Price movement is generated locally for demonstration.
        It does not represent live exchange prices.
      </div>
    </section>
  )
}

export default MarketChart
