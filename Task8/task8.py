# Задача 18. Поменять местами пары последовательных локальных минимумов.

n = int(input("Введите количество элементов: "))
a = list(map(int, input("Введите элементы через пробел: ").split()))

if n < 0 or len(a) != n:
    print("Ошибка: неверное количество элементов.")
else:
    positions = []

    for i in range(1, n - 1):
        if a[i] < a[i - 1] and a[i] < a[i + 1]:
            positions.append(i)

    for i in range(0, len(positions) - 1, 2):
        j = positions[i]
        k = positions[i + 1]
        a[j], a[k] = a[k], a[j]

    print("Результат:", *a)
