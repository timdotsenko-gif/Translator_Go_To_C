package main

import "fmt"

func main() {
	var a int = 5
	var c string = "Proverka"

	fmt.Println("")
	fmt.Println("Variable Declaration:")
	fmt.Println("int: ", a)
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
	return
}
