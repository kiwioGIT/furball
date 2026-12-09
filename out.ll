define i32 @f1(i32 %arg_x, i32 %arg_y){
entry:
	%x_0_ptr = alloca i32
	store i32 %arg_x, ptr %x_0_ptr
	%y_1_ptr = alloca i32
	store i32 %arg_y, ptr %y_1_ptr


	%tmp_1_val = load i32, ptr %x_0_ptr
	%tmp_2_val = load i32, ptr %y_1_ptr
	%tmp_0_val = add i32 %tmp_1_val, %tmp_2_val
	ret i32 %tmp_0_val
}
define i32 @main(){
entry:


	%tmp_3_val = mul i32 10, 5
	%x_4_ptr = alloca i32
	store i32 %tmp_3_val, ptr %x_4_ptr
	%z_5_ptr = alloca i32
	store i32 40, ptr %z_5_ptr
	%tmp_5_val = load i32, ptr %x_4_ptr

	%tmp_6_val = load i32, ptr %z_5_ptr

	%tmp_4_val = call i32 @f1(i32 %tmp_5_val, i32 %tmp_6_val)
	store i32 %tmp_4_val, ptr %x_4_ptr
	%tmp_7_val = load i32, ptr %x_4_ptr
	ret i32 %tmp_7_val
}
