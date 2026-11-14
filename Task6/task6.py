def print_row(a, width, total_width):
    line = " ".join(str(x).center(width) for x in a)
    print(line.center(total_width).rstrip())


while True:
    print("\nВыберите режим:")
    print("0 - Выход")
    print("1 - Треугольник Паскаля (O(N^2))")
    print("2 - Формула соседних коэффициентов (O(N) для одной строки)")

    try:
        mode = int(input("Ваш выбор: "))
    except ValueError:
        print("Ошибка: введите 0, 1 или 2.")
        continue
    except EOFError:
        break

    if mode == 0:
        break

    if mode != 1 and mode != 2:
        print("Ошибка: такого режима нет.")
        continue

    try:
        n = int(input("Введите степень N: "))
    except ValueError:
        print("Ошибка: N должно быть целым числом.")
        continue
    except EOFError:
        break

    if n < 0:
        print("Ошибка: N должно быть неотрицательным.")
        continue

    middle = 1
    for i in range(1, n // 2 + 1):
        middle = middle * (n - i + 1) // i

    width = len(str(middle)) + 2
    total_width = (n + 1) * (width + 1) - 1

    print("\nТреугольник Паскаля:\n")

    if mode == 1:
        a = [1]

        for i in range(n + 1):
            print_row(a, width, total_width)

            if i < n:
                a.append(1)

                for j in range(i, 0, -1):
                    a[j] = a[j] + a[j - 1]

    else:
        for i in range(n + 1):
            a = [1]

            for j in range(1, i + 1):
                a.append(a[j - 1] * (i - j + 1) // j)

            print_row(a, width, total_width)
