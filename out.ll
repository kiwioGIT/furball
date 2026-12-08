define char @f10(i32 %x_0_ptr){
entry:
}
define i32 @f3(i32 %a_2_ptr, i32 %b_3_ptr){
entry:
	%tmp_1_val = load i32, ptr %a_2_ptr
	%tmp_0_val = mul i32 4, %tmp_1_val
	%x_5_ptr = alloca i32
	store i32 %tmp_0_val, ptr %x_5_ptr
	%tmp_3_val = load i32, ptr %x_5_ptr
	%tmp_2_val = icmp eq i32 %tmp_3_val, 10
	br i1 %tmp_2_val, label %label_0, label %label_1
%label_0:
	%c_6_ptr = alloca i32
	store i32 10, ptr %c_6_ptr
%label_1:
	%c_7_ptr = alloca i32
	store i32 20, ptr %c_7_ptr
%label_2:
	%tmp_4_val = load i32, ptr %x_5_ptr
	ret i32 %tmp_4_val
}
