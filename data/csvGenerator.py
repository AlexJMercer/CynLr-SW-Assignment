import csv
import random

numOfColumns = 10
numOfRows = 1000

def generateCSVFile(file_name, numOfColumns=numOfColumns, numOfRows=numOfRows):
    with open(file_name, 'w', newline='') as csvfile:
        writer = csv.writer(csvfile, delimiter=' ')
        for _ in range(numOfRows):
            row = [random.randint(0, 255) for _ in range(numOfColumns)]
            writer.writerow(row)

generateCSVFile(input("Enter filename (with .csv extension): "), int(input("Enter number of columns: ")), int(input("Enter number of rows: ")))