import sys, openpyxl
for path in sys.argv[1:]:
    print("="*100)
    print("FILE:", path)
    wb = openpyxl.load_workbook(path, data_only=True)
    for ws in wb.worksheets:
        print("-"*100)
        print("SHEET:", ws.title, ws.max_row, "x", ws.max_column)
        for row in ws.iter_rows(values_only=True):
            cells = ["" if c is None else str(c).replace("\n", " / ") for c in row]
            while cells and cells[-1] == "":
                cells.pop()
            if cells:
                print(" | ".join(cells))
