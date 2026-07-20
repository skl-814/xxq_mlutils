# realize elastic network

## workflow

- csv reader
- store to Dataset ds
- calc statistics value and emit abnormal data(?)
- Z score normalize
- train model on it(iterable)


## GUI

- title: something like " elastic net Mohs Hardness predict"

- nav bar(menu):(always shows on top of window)

- a start cover (show version, author, )
- a data plot scene ( support add new point by using mouse? ) 
	plot the normalized data points (the showed dimension (in total 2D) is selected by user using bottom below the plot area)(left), a info panel shows the basic info of loaded data(right)
- a train scene (a info panel shows the training status, a control panel with bottom to start training)(left), visualize the training process by plot(right)
- a predict scene (user can input values by keyboard(create a simple text widget that's controled by keyboard(like the arrow keys and tab,or get user's input when their mouse's position is in the area,use the simplest way)))
- a about scene (show something about the authors and this proj, fill it with template text(i will modify and put the real info))
- try to use Microsoft YaHei or Cascadia font family to show the text(cascadia code is put in res/fonts).if it's possible, support showing zh_cn.
- use something like MeasureTextEx() from raylib to organize the widgets in a way that's easier to maintain