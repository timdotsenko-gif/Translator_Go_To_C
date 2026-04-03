package main

import "fmt"

func main() {
	var a int = 5
	var b int = 2
	var pi float = 1.337
	var c string = "Hello, its Test"
	var flag int = 1

	fmt.Println("")
	fmt.Println("Variable Declaration:")
	fmt.Println("int: ", a)
	fmt.Println("double: ", b)
	fmt.Println("float: ", pi)
	fmt.Println("flag: ", flag)
	fmt.Println("string: ", c)

	fmt.Println("")
	fmt.Println("Arithmetic Operations:")
	var plus int = a + 2
	var umnojenie int = a * 2
	var minus int = 10 - 7
	var delenie int = 10 / 2
	fmt.Println("Addition: ", plus)
	fmt.Println("Multiplication: ", umnojenie)
	fmt.Println("Subtraction: ", minus)
	fmt.Println("Division: ", delenie)

	fmt.Println("")
	fmt.Println("Comparison and if/else:")
	if a < 50 {
		fmt.Println("if: Its good")
	}
	if a < 1 {
		fmt.Println("if: Its bad")
	} else {
		fmt.Println("else: Its good")
	}

	fmt.Println("")
	fmt.Println("For loop:")
	var n int = 4
	for n > 0 {
		fmt.Println("All good")
		n--
	}

	fmt.Println("")
	fmt.Println("Bool:")
	var ok bool = true
	var no bool = false
	fmt.Println("ok: ", ok)
	fmt.Println("no: ", no)
	if ok {
		fmt.Println("if bool: true branch")
	}
	if no == false {
		fmt.Println("bool == false ok")
	}
	if ok && true {
		fmt.Println("bool && ok")
	}

	fmt.Println("")

	return
}
