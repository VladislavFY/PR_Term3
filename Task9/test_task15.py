import random
import tempfile
from decimal import Decimal
from fractions import Fraction

import task15


RANDOM_TESTS = 300
SAMPLE = "4\n0 0\n2 0\n2 2\n0 2\n\n4\n5 0\n7 0\n7 2\n5 2\n"


def points(values):
    result = []

    for x, y in values:
        result.append((Fraction(str(x)), Fraction(str(y))))

    return result


def rectangle(x1, y1, x2, y2):
    return points([(x1, y1), (x2, y1), (x2, y2), (x1, y2)])


def check_result(actual, expected, name):
    if actual == expected:
        return 0

    print("FAILED:", name)
    print("Expected:", expected)
    print("Got:", actual)
    return 1


def report_group(name, total, failed):
    print(f"{name}: {total - failed} / {total} passed.")
    return total, failed


def point_tests():
    cases = [
        ("Projection inside the segment", (1, 2), (0, 0), (3, 0), 4),
        ("Projection before the segment", (-2, 3), (0, 0), (3, 0), 13),
        ("Projection after the segment", (5, 3), (0, 0), (3, 0), 13),
        ("Zero-length segment", (3, 4), (0, 0), (0, 0), 25),
    ]
    failed = 0

    for name, p, a, b, expected in cases:
        p, a, b = points([p, a, b])
        actual = task15.point_distance_squared(p, a, b)
        failed += check_result(actual, expected, name)

    return report_group("Point tests", len(cases), failed)


def segment_tests():
    cases = [
        ("Crossing segments", (0, 0), (4, 4), (0, 4), (4, 0), 0),
        ("Collinear disjoint segments", (0, 0), (1, 0), (3, 0), (5, 0), 4),
        ("Parallel segments", (0, 0), (4, 0), (1, 3), (3, 3), 9),
        ("Touching segment endpoints", (0, 0), (1, 0), (1, 0), (2, 1), 0),
    ]
    failed = 0

    for name, a, b, c, d, expected in cases:
        a, b, c, d = points([a, b, c, d])
        actual = task15.segment_distance_squared(a, b, c, d)
        failed += check_result(actual, expected, name)

    return report_group("Segment tests", len(cases), failed)


def polygon_tests():
    cases = [
        ("Separate squares", rectangle(0, 0, 2, 2), rectangle(5, 0, 7, 2), 9),
        ("Diagonal gap", rectangle(0, 0, 1, 1), rectangle(3, 4, 4, 5), 13),
        ("Crossing polygons", rectangle(-3, -1, 3, 1), rectangle(-1, -3, 1, 3), 0),
        ("Containment", rectangle(0, 0, 10, 10), rectangle(2, 2, 3, 3), 0),
        ("Reversed containment", rectangle(2, 2, 3, 3), rectangle(0, 0, 10, 10), 0),
        ("Touching edges", rectangle(0, 0, 2, 2), rectangle(2, 0, 4, 2), 0),
        ("Touching vertices", rectangle(0, 0, 2, 2), rectangle(2, 2, 4, 4), 0),
        ("Identical polygons", rectangle(0, 0, 2, 2), rectangle(0, 0, 2, 2), 0),
        ("Concave polygon",
         points([(0, 0), (4, 0), (4, 1), (1, 1), (1, 4), (0, 4)]),
         rectangle(2, 2, 3, 3), 1),
        ("Slanted edge",
         points([(0, 0), (4, 0), (2, 4)]),
         points([(4, 2), (5, 2), (4, 3)]), Fraction(4, 5)),
        ("Exact decimal gap",
         rectangle(0, 0, "0.1", 1),
         rectangle("0.1000000000000000000000000001", 0, 1, 1), Fraction(1, 10 ** 56)),
        ("Large intermediate values",
         rectangle("1e308", 0, "1.1e308", "1e307"),
         rectangle("1.2e308", 0, "1.3e308", "1e307"), Fraction("1e614")),
        ("Small intermediate values",
         rectangle(0, 0, "1e-300", "1e-300"),
         rectangle("3e-300", 0, "4e-300", "1e-300"), Fraction("4e-600")),
    ]
    failed = 0
    total = len(cases)

    for name, first, second, expected in cases:
        actual = task15.polygon_distance_squared(first, second)
        failed += check_result(actual, expected, name)

    first = points([(0, 0), (4, 0), (2, 4)])
    second = points([(4, 2), (5, 2), (4, 3)])

    for i in range(3):
        for j in range(3):
            a = first[i:] + first[:i]
            b = second[j:] + second[:j]
            actual = task15.polygon_distance_squared(a[::-1], b)
            failed += check_result(actual, Fraction(4, 5), f"Boundary order {i}, {j}")
            total += 1

    return report_group("Polygon tests", total, failed)


def random_tests():
    # Use a fixed seed, just as in the C++ automatic tests.
    generator = random.Random(1)
    failed = 0

    for i in range(RANDOM_TESTS):
        x1 = generator.randint(-100, 100)
        y1 = generator.randint(-100, 100)
        x2 = x1 + generator.randint(1, 20)
        y2 = y1 + generator.randint(1, 20)
        x3 = generator.randint(-100, 100)
        y3 = generator.randint(-100, 100)
        x4 = x3 + generator.randint(1, 20)
        y4 = y3 + generator.randint(1, 20)

        dx = max(x3 - x2, x1 - x4, 0)
        dy = max(y3 - y2, y1 - y4, 0)
        expected = dx * dx + dy * dy

        first = rectangle(x1, y1, x2, y2)
        second = rectangle(x3, y3, x4, y4)
        actual = task15.polygon_distance_squared(first, second)
        failed += check_result(actual, expected, f"Random rectangle pair {i + 1}")

    return report_group("Random tests", RANDOM_TESTS, failed)


def number_tests():
    valid = ["0", "-0", "+2", ".5", "2.", "-1.25e+2", "1e308", "5e-324", "0e-999999999",
             str(task15.MAX_NUMBER), str(task15.MIN_NUMBER)]
    invalid = ["abc", "1,5", "1_0", "1__0", "--1", "NaN", "sNaN", "inf",
               "-Infinity", "1e309", "-1e309", "1e-400", "1e1000000",
               " 1", "1 ", "１２"]
    above_max = Fraction(task15.MAX_NUMBER) + 1
    invalid.append(str(above_max.numerator))
    failed = 0

    for text in valid:
        actual = task15.read_number(text, 1)
        expected = Fraction(Decimal(text))
        failed += check_result(actual, expected, f"Valid number {text!r}")

    for text in invalid:
        try:
            task15.read_number(text, 1)
        except ValueError:
            continue

        print("FAILED: invalid number was accepted:", repr(text))
        failed += 1

    return report_group("Number validation", len(valid) + len(invalid), failed)


def polygon_validation_tests():
    invalid = [
        [(0, 0), (1, 1)],
        [(0, 0), (2, 0), (0, 2), (2, 0)],
        [(0, 0), (1, 0), (2, 0)],
        [(0, 0), (4, 4), (0, 4), (3, 0)],
        [(0, 0), (3, 0), (1, 0), (1, 2), (0, 2)],
        [(0, 0), (4, 0), (4, 4), (2, 0), (0, 4)],
    ]
    failed = 0

    for values in invalid:
        try:
            task15.check_polygon(points(values), 1)
        except ValueError:
            continue

        print("FAILED: invalid polygon was accepted:", values)
        failed += 1

    first = rectangle(0, 0, 2, 2)
    actual = task15.check_polygon(first + [first[0]], 1)
    failed += check_result(actual, first, "Repeated closing vertex")

    first = points([(0, 0), (1, 0), (2, 0), (2, 2), (0, 2)])
    actual = task15.check_polygon(first, 1)
    failed += check_result(actual, first, "Collinear forward vertices")

    return report_group("Polygon validation", len(invalid) + 2, failed)


def write_file(file_name, text, encoding="utf-8"):
    with open(file_name, "w", encoding=encoding) as file:
        file.write(text)


def file_tests():
    invalid = [
        "", "\n \n", "2\n0 0\n1 1\n", "3.0\n0 0\n1 0\n0 1\n",
        "1000000000000000000000000000000000000000000\n0 0\n",
        "3\n0 0\n1 0\n0 1\n",
        SAMPLE.replace("0 0\n", "0 0 0\n", 1),
        SAMPLE.replace("0 0\n", "0\n", 1),
        SAMPLE.replace("0 0\n", "text 0\n", 1),
        SAMPLE + "99 99\n",
    ]
    failed = 0

    with tempfile.TemporaryDirectory() as directory:
        # A non-English file name is intentional input data.
        file_name = directory + "/два многоугольника.txt"

        for encoding in ["utf-8", "utf-8-sig"]:
            write_file(file_name, "\n" + SAMPLE + "\n", encoding)
            first, second = task15.read_polygons(file_name)
            actual = task15.polygon_distance_squared(first, second)
            failed += check_result(actual, 9, "File with spaces, Unicode and blank lines")

        for text in invalid:
            write_file(file_name, text)

            try:
                task15.read_polygons(file_name)
            except ValueError:
                continue

            print("FAILED: invalid file contents were accepted:", repr(text))
            failed += 1

        try:
            task15.read_polygons(directory + "/missing.txt")
            print("FAILED: missing file was accepted.")
            failed += 1
        except FileNotFoundError:
            pass

        try:
            task15.read_polygons(directory)
            print("FAILED: a directory was accepted as a file.")
            failed += 1
        except IsADirectoryError:
            pass

        with open(file_name, "wb") as file:
            file.write(b"\xff\xfe\x00")

        try:
            task15.read_polygons(file_name)
            print("FAILED: invalid UTF-8 was accepted.")
            failed += 1
        except UnicodeError:
            pass

    return report_group("File tests", len(invalid) + 5, failed)


def filename_tests():
    cases = [
        ('"My data/two polygons.txt"', "My data/two polygons.txt"),
        ("'My data/two polygons.txt'", "My data/two polygons.txt"),
        ("My data/two polygons.txt", "My data/two polygons.txt"),
        ('"  data.txt  "', "  data.txt  "),
        ('"Мои данные/точки.txt"', "Мои данные/точки.txt"),
    ]
    invalid = ["", "   ", '""', "file\0.txt"]
    failed = 0

    for text, expected in cases:
        actual = task15.prepare_filename(text).as_posix()
        failed += check_result(actual, expected, "File name handling")

    path = task15.prepare_filename("~/polygons.txt")
    failed += check_result(path.is_absolute() and path.name == "polygons.txt", True, "Home directory")

    for text in invalid:
        try:
            task15.prepare_filename(text)
        except ValueError:
            continue

        print("FAILED: invalid file name was accepted:", repr(text))
        failed += 1

    return report_group("File name tests", len(cases) + len(invalid) + 1, failed)


def result_tests():
    cases = [
        (Fraction(0), Decimal(0)),
        (Fraction(9), Decimal(3)),
        (Fraction("1e614"), Decimal("1e307")),
        (Fraction("4e-600"), Decimal("2e-300")),
    ]
    failed = 0

    for squared, expected in cases:
        actual = task15.get_distance(squared)
        failed += check_result(actual, expected, "Square root and output range")

    for value in [Fraction(task15.MAX_NUMBER), Fraction(task15.MIN_NUMBER)]:
        actual = task15.get_distance(value * value)
        failed += check_result(actual.is_finite(), True, "Exact range boundary")

    first = points([("-1.7e308", 0), ("-1.6e308", 0), ("-1.7e308", 1)])
    second = points([("1.6e308", 0), ("1.7e308", 0), ("1.6e308", 1)])

    try:
        task15.get_distance(task15.polygon_distance_squared(first, second))
        print("FAILED: result overflow was not detected.")
        failed += 1
    except OverflowError:
        pass

    first = rectangle(0, 0, 1, 1)
    second = rectangle("1." + "0" * 324 + "1", 0, 2, 1)

    try:
        task15.get_distance(task15.polygon_distance_squared(first, second))
        print("FAILED: a result below the positive range was accepted.")
        failed += 1
    except ArithmeticError as error:
        failed += check_result("too small" in str(error), True, "Result below the positive range")

    return report_group("Result range tests", len(cases) + 4, failed)


def automatic_test():
    results = [
        point_tests(), segment_tests(), polygon_tests(), random_tests(),
        number_tests(), polygon_validation_tests(), file_tests(),
        filename_tests(), result_tests(),
    ]
    total = 0
    failed = 0

    for count, errors in results:
        total += count
        failed += errors

    print(f"\nPassed: {total - failed} / {total}")

    if failed == 0:
        print("All tests passed.")
        return 0

    print("There is an error in the program.")
    return 1


if __name__ == "__main__":
    raise SystemExit(automatic_test())
