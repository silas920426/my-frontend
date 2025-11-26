document.addEventListener("DOMContentLoaded", function() {
    // --------- 折線圖 ---------
    const tempLineCtx = document.getElementById('tempLineChart').getContext('2d');
    const humLineCtx = document.getElementById('humLineChart').getContext('2d');

    const tempLineChart = new Chart(tempLineCtx, {
        type: 'line',
        data: { labels: [], datasets: [{ label: 'Temperature (°C)', data: [], borderColor: 'red', fill: false, tension: 0.2 }] },
        options: { responsive: true, animation: false, scales: { x: { title: { display: true, text: 'Time' } }, y: { beginAtZero: false } } }
    });

    const humLineChart = new Chart(humLineCtx, {
        type: 'line',
        data: { labels: [], datasets: [{ label: 'Humidity (%)', data: [], borderColor: 'blue', fill: false, tension: 0.2 }] },
        options: { responsive: true, animation: false, scales: { x: { title: { display: true, text: 'Time' } }, y: { beginAtZero: false } } }
    });

    // --------- Gauge Canvas ---------
    const tempGaugeCtx = document.getElementById('tempGauge').getContext('2d');
    const humGaugeCtx = document.getElementById('humGauge').getContext('2d');

    // 初始值
    let tempValue = 0, humValue = 0;

    function drawGauge(ctx, value, color) {
        const width = ctx.canvas.width;
        const height = ctx.canvas.height;

        const radius = Math.min(width, height) * 0.7; // 調整比例
        const centerX = width / 2 ; // 中心稍微右移
        const centerY = height * 0.85; // 底盤靠下

        ctx.clearRect(0, 0, width, height);

        // 畫半圓底盤
        ctx.beginPath();
        ctx.arc(centerX, centerY, radius, Math.PI, 0, false);
        ctx.lineWidth = 20;
        ctx.strokeStyle = '#eee';
        ctx.stroke();

        // 畫彩色區域
        ctx.beginPath();
        ctx.arc(centerX, centerY, radius, Math.PI, Math.PI + Math.PI * (value / 100), false);
        ctx.lineWidth = 20;
        ctx.strokeStyle = color;
        ctx.stroke();

        // 畫指針
        const angle = Math.PI + Math.PI * (value / 100);
        ctx.beginPath();
        ctx.moveTo(centerX, centerY);
        ctx.lineTo(centerX + radius * Math.cos(angle), centerY + radius * Math.sin(angle));
        ctx.lineWidth = 4;
        ctx.strokeStyle = 'black';
        ctx.stroke();

        // 顯示數值
        ctx.font = '22px Arial';
        ctx.fillStyle = 'black';
        ctx.textAlign = 'center';
        ctx.fillText(Math.round(value), centerX, centerY + 20);
    }

    // --------- 每秒更新 ---------
    setInterval(async () => {
        try {
            const response = await fetch('/api/sensor-data');
            const data = await response.json();
            if (!data || data.length === 0) return;

            const latest = data.slice(-10);
            const labels = latest.map(d => d.timestamp);
            const temps = latest.map(d => d.temp);
            const hums = latest.map(d => d.hum);

            // 更新折線圖
            tempLineChart.data.labels = labels;
            tempLineChart.data.datasets[0].data = temps;
            tempLineChart.update();

            humLineChart.data.labels = labels;
            humLineChart.data.datasets[0].data = hums;
            humLineChart.update();

            // 更新 Gauge
            const latestValue = latest[latest.length-1];
            tempValue = latestValue.temp;
            humValue = latestValue.hum;

            drawGauge(tempGaugeCtx, tempValue, 'red');
            drawGauge(humGaugeCtx, humValue, 'blue');

        } catch (err) {
            console.error('Failed to fetch data:', err);
        }
    }, 1000);
});
