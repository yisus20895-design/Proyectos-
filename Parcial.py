val = True
regAnimal = {"Perros": 0, "Gatos": 0, "Ave": 0, "Otro": 0}
caja = 0

print("Bienvenido al menú de la clinica veterinaria")
print("---------------------------------------------")

while val == True:
    
    try:
        print("1. 'Registrar mascotas'")
        print("2. 'Ver registro de pacientes'")
        print("3. 'Ver registros de dinero'")
        print("4. 'Cerrar caja'")
        print("----------------")
        dato = input("Ingrese una opción: ")
        
       
        if dato == "Registrar mascotas" :
            while dato == "Registrar mascotas":
               
                try:
                    perro = 50000
                    gato = 40000
                    ave = 30000
                    otro = 25000
                    print("1. 'Perros' (50.000)")
                    print("2. 'Gatos' (40.000)")
                    print("3. 'Aves' (30.000)")
                    print("4. 'Otro' (25.000)")
                    print("5. Regresar al menu de inicio 'exit' ")
                    
                    mascota = input("Ingrese la opción a escoger: ")
                    print("--------------------------------------")
                    if mascota == "Perros":
                        print(perro)
                        regAnimal["Perros"] += 1
                        caja += 50000
                        
                    elif mascota == "Gatos":
                        print(gato)
                        regAnimal["Gatos"] += 1
                        caja += 40000

                    elif mascota == "Ave":
                        print(ave)
                        regAnimal["Ave"] += 1
                        caja += 30000

                    elif mascota == "Otro":
                        print(otro)
                        regAnimal["Otro"] += 1
                        caja += 25000            

                    elif mascota == "exit":
                        break
                    else:
                        print("Escriba exactamente igual la opcion como se muestra en los ''")
                        
        
                    
                except ValueError:
                    print("Ingrese correctamente la opcion ")
                    
        elif dato == "Ver registro de pacientes" :
            while dato == "Ver registro de pacientes" :
                try:
                    ver = input("Desea ver la lista de pacientes registrados (si/no): ")
                    
                    if ver == "si":
                        print(regAnimal)
                    elif ver == "no":
                        break 
                    else:
                        print("Error ingrese un valor adecuado")              
                        
                    
                except:
                    print
                    
        elif dato == "Ver registros de dinero" :
            while dato =="Ver registros de dinero" :
                try:
                    diner = input("Desea ver total de dinero? (si/no): ")
                    if diner == "si":
                        print(caja)
                    elif diner == "no":
                        break
                    else:
                        print("Error ingrese un valor adecuado")
                except:
                    print()
                    
        elif dato == "Cerrar caja" :
            val = False
            break
        else:
            print("Ingrese bien")
    except ValueError:
        print("Error de valor no se permiten valores numericos")
