# modulor
一个 cxx 模块化的简单框架

TODO:

IMoudle 接口：
    ShutDown 
        1. 停止接收新消息；
        2. 清理未开始消息（cancel/drain）；
        3. Jion 正在执行任务；
        4. 销毁依赖 break dependency。