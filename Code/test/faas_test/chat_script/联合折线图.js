option = {
  title: {
    text: 'Invoke'
  },
  tooltip: {
    trigger: 'axis'
  },
  legend: {
    data: ['fn 5s', 'boesfs 5s', 'fn 30s', 'boesfs 30s', 'fn 60s', 'boesfs 60s']
  },
  grid: {
    left: '3%',
    right: '4%',
    bottom: '3%',
    containLabel: true
  },
  toolbox: {
    feature: {
      saveAsImage: {}
    }
  },
  xAxis: {
    type: 'category',
    boundaryGap: false,
    data: ['1', '2', '3', '4', '5', '6', '7', '8', '9', '10'],
    name: '执行次数',
    nameLocation: 'center'
  },
  yAxis: {
    type: 'value',
    name: '执行时间'
  },
  series: [
    {
      name: 'fn 5s',
      type: 'line',
      data: [0.737, 0.036, 0.032, 0.037, 0.034, 0.036, 0.036, 0.036, 0.042, 0.034],
    },
    {
      name: 'boesfs 5s',
      type: 'line',
      data: [0.096, 0.011, 0.013, 0.011, 0.010, 0.011, 0.010, 0.010, 0.012, 0.012],
    },
    {
      name: 'fn 30s',
      type: 'line',
      data: [0.705, 1.267, 1.179, 1.745, 1.382, 1.653, 1.843, 1.474, 1.635, 1.405],
    },
    {
      name: 'boesfs 30s',
      type: 'line',
      data: [0.085, 0.011, 0.089, 0.011, 0.104, 0.011, 0.122, 0.011, 0.078, 0.011],
    },
    {
      name: 'fn 60s',
      type: 'line',
      data: [0.714, 0.988, 1.006, 1.043, 1.062, 1.020, 1.072, 0.995, 1.036, 0.979],
    },
    {
      name: 'boesfs 60s',
      type: 'line',
      data: [0.113, 0.095, 0.090, 0.082, 0.091, 0.092, 0.090, 0.092, 0.087, 0.082],
    },
  ]
};