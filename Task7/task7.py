# Задача 16. Нормировка по формуле из условия.

n = int(input("Введите количество элементов: "))
a = list(map(float, input("Введите элементы через пробел: ").split()))

if n <= 0 or len(a) != n:
    print("Ошибка: неверное количество элементов.")
else:
    minimum = min(a)
    maximum = max(a)

    if maximum != minimum:
        for i in range(n):
            a[i] = minimum + (a[i] - minimum) / (maximum - minimum)

    print("Результат:", *a)
