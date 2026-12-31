global_constant : i32 = 5;
global_variable: i32 = 8;


global_func: (i32, i32) -> void : (z: i32, x: i32) -> void {
    if global_constant {
        global_variable = 5;
    }
}