from collections import namedtuple
val = True

monto = 0
#Tupla de producto "Casi diccionario" lo uso para ponerle mas datos a cada producto individual
producto = namedtuple("Productos", ["Nombre", "cantidad", "precio"])

pila_Caja =[]
while val == True:
    try:
        print("===================================================")
        print("   SISTEMA DE GESTIÓN - SUPERMERCADO LA CANASTA")
        print("===================================================")
        print("1. Registrar nuevo pedido a domicilio")
        print("2. Despachar siguiente pedido")
        print("3. Ver pedidos pendientes en espera")
        print("4. Escanear producto en caja")
        print("5. Deshacer último producto escaneado en caja")
        print("6. Ver estado actual de la caja")
        print("7. Salir")
        print("===================================================")
        opcion = int(input("Seleccione una opcion: "))

        if opcion == 1:
            while True:
                cliente = input("Nombre del cliente: ")
                print(f"Nombre del cliente: {cliente}")
                print(f"Monto total del pedido ($): {monto}")
        elif opcion == 2:
            print()
        elif opcion == 3:
            print()

        elif opcion == 4:
            #Escaner del producto
            while True:
                print("---------Escanear producto---------")
                Nombre = input("Nombre del producto: ")
                #Para salir del ciclo
                if Nombre == "":
                    break
                
                cantidad = int(input("Cantidad del producto: "))
                precio = float(input("Ingresar precio unitario del producto: "))
                #Se agrega a la tupla   
                p1 = producto(Nombre=f"{Nombre}", cantidad=cantidad,precio=precio )
                #acumular el precio total del producto
                subtotal = cantidad * precio
                monto = monto + subtotal
                #Agregar al vector para la pila y usar el LIFO
                pila_Caja.append(p1)
                print("========================================\n")
                print(f"Nombre del producto: {p1.Nombre}")
                print(f"Cantidad del producto: {p1.cantidad}")
                print(f"Precio del producto: {p1.precio}\n")

                print(f"\n[CAJA] Escaneado: {p1.Nombre} | Precio unitario: {p1.precio}\n")
                print("----------- CARRITO ACTUAL -------------")
                #Para que salga cada producto debajo de otro (apilar)
                for i, j in enumerate(pila_Caja, start=1):
                    #Para multiplicar el precio por la cantidad
                    total  = j.cantidad * j.precio
                    #Muestra el producto con su respectiva cantidad y precio final
                    print(f"{i}. {j.Nombre} | Cantidad: {j.cantidad} | Total: ${total}")
                print()
                #Precio Total Parcial
                print(f"TOTAL PARCIAL: ${monto}")
        elif opcion == 5:
            if len(pila_Caja) > 0:
                Deshacer = pila_Caja.pop()
                subtotalM = Deshacer.cantidad * Deshacer.precio
                monto = monto - subtotalM
                print(f"\n[ANULADO] Se removió el último producto: {Deshacer.Nombre} | {Deshacer.precio}")
                print("----------- CARRITO ACTUAL -------------")
                
                for i, j in enumerate(pila_Caja, start=1):
                    total  = j.cantidad * j.precio
                    print(f"{i}. {j.Nombre} | Cantidad: {j.cantidad} | Total: ${total}")
                print()
                #Precio Total Parcial
                print(f"TOTAL PARCIAL: ${monto}")
            else:
                print("No hay productos en caja")
        elif opcion == 6:
            print("\n---------------- [ESTADO ACTUAL CAJA]----------------")
            for i, j in enumerate(pila_Caja, start=1):
                total  = j.cantidad * j.precio
                print(f"{i}. {j.Nombre} | Cantidad: {j.cantidad} | Total: ${total}")
            print()
            
            print(f"TOTAL PARCIAL: ${monto}")
        elif opcion == 7:
            val = False


    except: 
        print("Error de dato, vuelva a ingresar un dato correspondiente (1 - 7)")
