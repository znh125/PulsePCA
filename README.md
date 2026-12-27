# PulsePCA · 从两个传感器发现异常

温度 25.5 °C、湿度 67.5% 都曾出现在温室的正常范围里。为什么同时读到这两个数，程序却会报警？

用 C++17 从零实现二维主成分分析（PCA）。[FrameGarden](https://github.com/znh125/FrameGarden) 的模拟记录里，温度升高时湿度通常下降。这个小模型从正常样本学习两者的关系，用两个方向解释新读数。

## 跑一次实验

Windows 用户可在 [Releases](https://github.com/znh125/PulsePCA/releases) 下载压缩包，解压后双击 `demo.cmd`。从源码构建只需要 C++17、CMake 和 Ninja。

~~~sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/pulse samples/greenhouse.csv samples/probe.csv 3
~~~

第一个文件用于训练，第二个文件只用于推理。第三个参数为可选报警阈值，默认 3。程序向标准输出写 CSV，向标准错误输出汇总。可用 `> result.csv` 保存结果。

| 序号 | 温度 / 湿度 | 沿主轴 | 偏离主轴 | 判断 |
|---|---|---:|---:|---|
| 2005 | 25.5 °C / 67.5% | 0.12 | 8.41 | mismatch，组合反常 |
| 2008 | 30.0 °C / 46.1% | 4.44 | 0.39 | extreme，沿原有趋势走出常见范围 |

把最后一个参数改成 5，预测哪一条还会报警。再把 [probe.csv](samples/probe.csv) 的第 2005 条湿度改为 58.4%，与下一行对照。整个实验使用模拟数据，10 条手工构造的观测用于演示判定边界。

## 模型怎样学习

[model.hpp](src/model.hpp) 中的 Trainer 每收到一条记录就更新均值、方差和协方差，训练只保存计数和五个统计量。两个通道标准化后，协方差矩阵对角线都是 1，非对角线是相关系数 r。样本测得 r ≈ −0.956，故第一主轴沿着温度上升、湿度下降的方向。

设标准化后的读数为 x 和 y。本例沿主轴的得分为 `|x − y| / √(2(1 + |r|))`，偏离主轴为 `|x + y| / √(2(1 − |r|))`。正相关时两个分子的加减号互换。取两个得分的最大值与阈值比较。计算分母时把 |r| 上限设为 0.999，以免完全相关时除零。得分表示标准化距离，不能解读为故障概率。

[输入程序](src/main.cpp) 接受 FrameGarden 导出的原始 CSV，跳过 CRC 错误和重复帧。也支持表头为 `sequence,temperature_c,humidity_pct` 的简单无引号 CSV。至少需要 10 条有变化的正常读数，每份文件最多 20 万行。训练与推理按行处理，输出暂存在内存中，整份输入检查成功后才打印。

模型假设正常关系接近线性。更换传感器或季节后要重新采集基线。实际部署需要用独立数据评估误报与漏报。项目由 Codex 辅助编写。
