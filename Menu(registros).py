from ListaDeUsuarios import Usuarios
from ListaDeUsuarios import Contraseñas

#Usuario admin: Administrador
#Contraseña admin: 123456

#Menu

val = True
while val == True:
    try:
        print("====================================")
        print("........Menu de Registros.......")
        print("[1] Registro de usuarios")
        print("[2] Login/iniciar sesion")
        print("[3] Ver listado de usuarios registrados")
        print("[0] Cerrar menu")

        opcion = int(input("Ingrese opcion a ejecutar: "))
        #registros
        if opcion == 1:
            try:
                #opciones en registro
                print("\n=======REGISTRO DE USUARIOS=======")
                print("[1] Registrar")
                print("[2] Cancelar registro")
                op = int(input("Ingresa opcion: "))
                vall = True
               

                #Proceso de registro
                while vall == True:
                    if op == 1:
                        usuario = str(input("Ingresar nombre de usuario: "))
                        #Si el usuario creado ya existe no se guarda
                        if usuario in Usuarios:
                            print("Este usuario ya existe en la base de datos")
                            
                        #Sino, te deja crear el usuario  
                        else:
                            contraseña = str(input("Ingresar contraseña: "))
                            Usuarios.append(usuario)
                            Contraseñas.append(contraseña)
                            print("Registro exitoso")
                            continue
                    elif op == 2:
                        vall =False

                    
            except:
                print("Error de dato")
        #INICIO DE SESION
        elif opcion == 2:
            print("\n=======INICIAR SESIÓN=======")
            loginUsu = str(input("Ingrese su nombre de usuario: "))
            logincontra = str(input("Ingrese su contraseña: "))

            #verificar si existe el usuario en la lista 'Usuarios'
            if loginUsu in Usuarios:
                if logincontra in Contraseñas:
                    print("ingreso exitoso")
                    print(f"===BIENVENIDO: {loginUsu} ===")
                else:
                   print("Contraseña invalida")
            else: 
                print(f"Su usuario: {loginUsu} no se encuentra")



        elif opcion == 3:
            #verificar
            verificarUsuario = str(input("Ingrese usuario administrador: "))
            verificarContraseña = str(input("Ingrese contraseña del administrador: "))
            #funcion verificar si el usuario y la contraseña son del administrador que esta en el indice 0 de ambas lista
            if verificarUsuario ==  Usuarios[0]:
                #Esta es para verificar si en verdad es la contraseña del admin pq puede haber algun usuario con la misma, pero en realidad no es él
                if verificarContraseña == Contraseñas[0]:
                    print("Accesos permitido\n")
                    print(Usuarios)
                    print(Contraseñas)
                else:
                    print("Contraseña Incorrecta")
            else:
                print("Acceso denegado, no es el administrador")


        elif opcion == 0:
            break       

    except ValueError:
        print("\n////Error de dato/////")



































            #         if verificarUsuario in Usuarios:
            #     buscar= Usuarios.index(verificarUsuario)
            #     if verificarContraseña in Contraseñas:
            #         if verificarContraseña == '123456':
            #             print("Acceso permitido")
            #             if verificarUsuario == 'Administrador':
            #                 print("Ingreso el admin")
            #                 print(Usuarios)
            #                 print(Contraseñas)
            #             else:
            #                 print("Acceso denegado")
            #         else:
            #             print("Acceso denegado")
            #     else:
            #         print("Contraseña incorrecta")
            # else:
            #     print("El usuario ingresado no existe")