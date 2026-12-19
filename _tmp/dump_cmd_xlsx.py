# -*- coding: utf-8 -*-
import sys

import openpyxl

sys.stdout.reconfigure(encoding='utf-8')
path = r'掌锐老化柜温控板定义.xlsx'
wb = openpyxl.load_workbook(path, data_only=True)
for ws in wb.worksheets:
    print('=' * 20, ws.title, ws.max_row, 'x', ws.max_column, 'merged:', [str(r) for r in ws.merged_cells.ranges])
    for row in ws.iter_rows(min_row=1, max_row=ws.max_row, max_col=ws.max_column):
        vals = []
        for c in row:
            v = '' if c.value is None else str(c.value).replace('\n', ' / ')
            vals.append(v)
        if any(vals):
            print(f'{row[0].row:>3} | ' + ' | '.join(vals))
