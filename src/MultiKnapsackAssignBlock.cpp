/*--------------------------------------------------------------------------*/
/*------------------- File MultiKnapsackAssignBlock.cpp --------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Implementation of the MultiKnapsackAssignBlock class.
 *
 * \author Federica Di Pasquale \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \author Antonio Frangioni \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \copyright &copy; by Federica Di Pasquale, Antonio Frangioni, Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*----------------------------- IMPLEMENTATION -----------------------------*/
/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "MultiKnapsackAssignBlock.h"

#include "LinearFunction.h"

#include <algorithm>

#include <numeric>

/*--------------------------------------------------------------------------*/
/*------------------------- NAMESPACE AND USING ----------------------------*/
/*--------------------------------------------------------------------------*/

using namespace SMSpp_di_unipi_it;

/*--------------------------------------------------------------------------*/
/*----------------------------- STATIC MEMBERS -----------------------------*/
/*--------------------------------------------------------------------------*/

// register MultiKnapsackAssignBlock in the Block factory

SMSpp_insert_in_factory_cpp_1( MultiKnapsackAssignBlock );

/*--------------------------------------------------------------------------*/
/*----------------- METHODS OF MultiKnapsackAssignBlock --------------------*/
/*--------------------------------------------------------------------------*/

void MultiKnapsackAssignBlock::load( Index n , Index r , Index m ,
				     std::vector< double > && Capacities ,
				     std::vector< double > && Profits ,
				     std::vector< double > && Weights ,
				     Subset && Classes )
{
 static const std::string _prfx = "MultiKnapsackAssignBlock::load: ";

 if( Capacities.size() != m )
  throw( std::invalid_argument( _prfx + "Capacities of the wrong size" ) );
 if( Profits.size() != n )
  throw( std::invalid_argument( _prfx + "Profits of the wrong size" ) );
 if( Weights.size() != n )
  throw( std::invalid_argument( _prfx + "Weights of the wrong size" ) );
 if( Classes.size() != n )
  throw( std::invalid_argument( _prfx + "Classes of the wrong size" ) );

 guts_of_destructor();  // discard the previous instance, if any

 f_N = n;
 f_R = r;
 f_M = m;
 v_C = std::move( Capacities );
 v_P = std::move( Profits );
 v_W = std::move( Weights );
 v_K = std::move( Classes );

 build( _prfx );

 if( anyone_there() )
  add_Modification( std::make_shared< NBModification >( this ) );

 }  // end( MultiKnapsackAssignBlock::load( memory ) )

/*--------------------------------------------------------------------------*/

void MultiKnapsackAssignBlock::load( std::istream & input , char frmt )
{
 static const std::string _prfx = "MultiKnapsackAssignBlock::load: ";

 guts_of_destructor();  // discard the previous instance, if any

 if( ! ( input >> eatcomments >> f_N ) )
  throw( std::invalid_argument( _prfx +
				"error reading the number of items" ) );
 if( ! ( input >> eatcomments >> f_R ) )
  throw( std::invalid_argument( _prfx +
				"error reading the number of classes" ) );
 if( ! ( input >> eatcomments >> f_M ) )
  throw( std::invalid_argument( _prfx +
				"error reading the number of knapsacks" ) );

 v_C.resize( f_M );
 for( auto & c : v_C )
  if( ! ( input >> eatcomments >> c ) )
   throw( std::invalid_argument( _prfx + "error reading the capacities" ) );

 v_P.resize( f_N );
 v_W.resize( f_N );
 v_K.resize( f_N );
 for( Index j = 0 ; j < f_N ; ++j ) {
  Index item;  // the index of the item, which is ignored
  if( ! ( input >> eatcomments >> item >> v_P[ j ] >> v_W[ j ] >> v_K[ j ] ) )
   throw( std::invalid_argument( _prfx + "error reading item " +
				 std::to_string( j ) ) );
  }

 build( _prfx );

 if( anyone_there() )
  add_Modification( std::make_shared< NBModification >( this ) );

 }  // end( MultiKnapsackAssignBlock::load( istream ) )

/*--------------------------------------------------------------------------*/

void MultiKnapsackAssignBlock::deserialize( const netCDF::NcGroup & group )
{
 static const std::string _prfx = "MultiKnapsackAssignBlock::deserialize: ";

 guts_of_destructor();  // discard the previous instance, if any

 const auto get_dim = [ & ]( const char * name ) -> Index {
  auto d = group.getDim( name );
  if( d.isNull() )
   throw( std::invalid_argument( _prfx + name + " dimension is required" ) );
  return( d.getSize() );
  };

 f_N = get_dim( "NItems" );
 f_R = get_dim( "NClasses" );
 f_M = get_dim( "NKnapsacks" );

 const auto get_var = [ & ]( const char * name , auto & v , Index size ) {
  v.resize( size );
  auto nv = group.getVar( name );
  if( nv.isNull() )
   throw( std::invalid_argument( _prfx + name + " are required" ) );
  if( size )
   nv.getVar( v.data() );
  };

 get_var( "Capacities" , v_C , f_M );
 get_var( "Profits" , v_P , f_N );
 get_var( "Weights" , v_W , f_N );
 get_var( "Classes" , v_K , f_N );

 build( _prfx );

 Block::deserialize( group );  // this issues the NBModification

 }  // end( MultiKnapsackAssignBlock::deserialize )

/*--------------------------------------------------------------------------*/

void MultiKnapsackAssignBlock::generate_abstract_variables(
						      Configuration * stvv )
{
 if( AR & HasVar )  // the Variable are there already
  return;           // nothing to do

 Block::generate_abstract_variables( stvv );  // these of the sub-Block

 AR |= HasVar;

 }  // end( MultiKnapsackAssignBlock::generate_abstract_variables )

/*--------------------------------------------------------------------------*/

void MultiKnapsackAssignBlock::generate_abstract_constraints(
						      Configuration * stcc )
{
 if( AR & HasCns )  // the Constraint are there already
  return;           // nothing to do

 // the linking Constraint use the Variable of the sub-Block
 generate_abstract_variables();

 // the class Constraint: sum_k y_{ik} <= 1 for each knapsack i - - - - - - -

 v_class.resize( f_M );
 for( Index i = 0 ; i < f_M ; ++i ) {
  LinearFunction::v_coeff_pair coeffs( f_R );
  for( Index k = 0 ; k < f_R ; ++k )
   coeffs[ k ] = { get_knapsack( i , k )->get_Var( 0 ) , 1 };

  v_class[ i ].set_lhs( - Inf< RowConstraint::RHSValue >() , eNoMod );
  v_class[ i ].set_rhs( 1 , eNoMod );
  v_class[ i ].set_function( new LinearFunction( std::move( coeffs ) ) ,
			     eNoMod );
  }

 // the assignment Constraint: sum_i x_{ij} <= 1 for each item j - - - - - -

 v_assign.resize( f_N );
 for( Index j = 0 ; j < f_N ; ++j ) {
  LinearFunction::v_coeff_pair coeffs( f_M );
  for( Index i = 0 ; i < f_M ; ++i )
   coeffs[ i ] = { get_knapsack( i , v_K[ j ] )->get_Var( v_pos[ j ] + 1 ) ,
		   1 };

  v_assign[ j ].set_lhs( - Inf< RowConstraint::RHSValue >() , eNoMod );
  v_assign[ j ].set_rhs( 1 , eNoMod );
  v_assign[ j ].set_function( new LinearFunction( std::move( coeffs ) ) ,
			      eNoMod );
  }

 add_static_constraint( v_assign , "assign" );
 add_static_constraint( v_class , "class" );

 // the select Constraint of the surrogate formulation: t_j <= sum_i x_{ij},
 // i.e., t_j - sum_i x_{ij} <= 0, for each item j - - - - - - - - - - - - -

 if( AR & HasSrg ) {
  const auto srg = get_surrogate();
  v_select.resize( f_N );
  for( Index j = 0 ; j < f_N ; ++j ) {
   LinearFunction::v_coeff_pair coeffs( f_M + 1 );
   coeffs[ 0 ] = { srg->get_Var( j ) , 1 };
   for( Index i = 0 ; i < f_M ; ++i )
    coeffs[ i + 1 ] = { get_knapsack( i , v_K[ j ] )->get_Var( v_pos[ j ]
							       + 1 ) , -1 };

   v_select[ j ].set_lhs( - Inf< RowConstraint::RHSValue >() , eNoMod );
   v_select[ j ].set_rhs( 0 , eNoMod );
   v_select[ j ].set_function( new LinearFunction( std::move( coeffs ) ) ,
			       eNoMod );
   }

  add_static_constraint( v_select , "select" );
  }

 Block::generate_abstract_constraints( stcc );  // these of the sub-Block

 AR |= HasCns;

 }  // end( MultiKnapsackAssignBlock::generate_abstract_constraints )

/*--------------------------------------------------------------------------*/

void MultiKnapsackAssignBlock::set_structure( Configuration * strc )
{
 static const std::string _prfx = "MultiKnapsackAssignBlock::set_structure: ";

 const auto s = asked_structure( strc );
 if( ( s < 0 ) || ( bool( s ) == bool( AR & HasSrg ) ) )
  return;  // nobody is choosing, or the formulation is the one there is

 if( AR & ( HasVar | HasCns ) )
  throw( std::logic_error( _prfx + "the abstract representation has been "
			   "generated already, hence the formulation can no "
			   "longer be changed" ) );

 if( s )
  add_surrogate();
 else {
  if( ! v_Block.back()->get_registered_solvers().empty() )
   throw( std::logic_error( _prfx + "a Solver is registered to the "
			    "surrogate sub-Block, which can not be "
			    "removed" ) );
  remove_surrogate();
  }

 if( anyone_there() )
  add_Modification( std::make_shared< NBModification >( this ) );

 }  // end( MultiKnapsackAssignBlock::set_structure )

/*--------------------------------------------------------------------------*/
/*------- Methods for reading the data of the MultiKnapsackAssignBlock -----*/
/*--------------------------------------------------------------------------*/

BinaryKnapsackBlock * MultiKnapsackAssignBlock::get_knapsack( Index i ,
							       Index k ) const
{
 if( ( i >= f_M ) || ( k >= f_R ) )
  throw( std::invalid_argument(
	       "MultiKnapsackAssignBlock::get_knapsack: invalid knapsack or "
	       "class" ) );

 return( static_cast< BinaryKnapsackBlock * >( v_Block[ i * f_R + k ] ) );

 }  // end( MultiKnapsackAssignBlock::get_knapsack )

/*--------------------------------------------------------------------------*/
/*----------------------- Methods for handling Solution --------------------*/
/*--------------------------------------------------------------------------*/

double MultiKnapsackAssignBlock::get_x( Index i , Index j ) const
{
 if( j >= f_N )
  throw( std::invalid_argument(
			  "MultiKnapsackAssignBlock::get_x: invalid item" ) );

 return( get_knapsack( i , v_K[ j ] )->get_x( v_pos[ j ] + 1 ) );
 }

/*--------------------------------------------------------------------------*/

double MultiKnapsackAssignBlock::get_y( Index i , Index k ) const
{
 return( get_knapsack( i , k )->get_x( 0 ) );
 }

/*--------------------------------------------------------------------------*/

double MultiKnapsackAssignBlock::get_t( Index j ) const
{
 if( j >= f_N )
  throw( std::invalid_argument(
			  "MultiKnapsackAssignBlock::get_t: invalid item" ) );

 if( AR & HasSrg )
  return( get_surrogate()->get_x( j ) );

 double t = 0;
 for( Index i = 0 ; i < f_M ; ++i )
  t += get_x( i , j );
 return( t );
 }

/*--------------------------------------------------------------------------*/
/*--- METHODS FOR LOADING, PRINTING & SAVING THE MultiKnapsackAssignBlock --*/
/*--------------------------------------------------------------------------*/

Block * MultiKnapsackAssignBlock::get_R3_Block( Configuration * r3bc ,
						Block * base , Block * father )
{
 if( r3bc )
  throw( std::invalid_argument( "MultiKnapsackAssignBlock::get_R3_Block: "
				"only the copy is supported" ) );

 MultiKnapsackAssignBlock * copy;
 if( base ) {
  copy = dynamic_cast< MultiKnapsackAssignBlock * >( base );
  if( ! copy )
   throw( std::invalid_argument( "MultiKnapsackAssignBlock::get_R3_Block: "
				 "base is not a MultiKnapsackAssignBlock" ) );
  }
 else
  copy = new MultiKnapsackAssignBlock( father );

 copy->load( f_N , f_R , f_M , std::vector< double >( v_C ) ,
	     std::vector< double >( v_P ) , std::vector< double >( v_W ) ,
	     Subset( v_K ) );

 // the copy has the formulation of this
 if( AR & HasSrg )
  copy->add_surrogate();

 // the sub-Block that load() has built are made copies of these of this,
 // with the items they have fixed, if any
 for( Index h = 0 ; h < v_Block.size() ; ++h )
  v_Block[ h ]->get_R3_Block( nullptr , copy->v_Block[ h ] , copy );

 return( copy );

 }  // end( MultiKnapsackAssignBlock::get_R3_Block )

/*--------------------------------------------------------------------------*/

void MultiKnapsackAssignBlock::map_back_solution( Block * R3B ,
						  Configuration * r3bc ,
						  Configuration * solc )
{
 auto copy = dynamic_cast< MultiKnapsackAssignBlock * >( R3B );
 if( ( ! copy ) || ( copy->f_N != f_N ) || ( copy->f_R != f_R ) ||
     ( copy->f_M != f_M ) )
  throw( std::invalid_argument( "MultiKnapsackAssignBlock::"
				"map_back_solution: R3B is not a copy" ) );

 // the surrogate sub-Block only if both have it
 const auto nb = std::min( v_Block.size() , copy->v_Block.size() );
 for( Index h = 0 ; h < nb ; ++h )
  v_Block[ h ]->map_back_solution( copy->v_Block[ h ] );

 }  // end( MultiKnapsackAssignBlock::map_back_solution )

/*--------------------------------------------------------------------------*/

void MultiKnapsackAssignBlock::map_forward_solution( Block * R3B ,
						     Configuration * r3bc ,
						     Configuration * solc )
{
 auto copy = dynamic_cast< MultiKnapsackAssignBlock * >( R3B );
 if( ( ! copy ) || ( copy->f_N != f_N ) || ( copy->f_R != f_R ) ||
     ( copy->f_M != f_M ) )
  throw( std::invalid_argument( "MultiKnapsackAssignBlock::"
				"map_forward_solution: R3B is not a copy" ) );

 // the surrogate sub-Block only if both have it
 const auto nb = std::min( v_Block.size() , copy->v_Block.size() );
 for( Index h = 0 ; h < nb ; ++h )
  v_Block[ h ]->map_forward_solution( copy->v_Block[ h ] );

 }  // end( MultiKnapsackAssignBlock::map_forward_solution )

/*--------------------------------------------------------------------------*/

void MultiKnapsackAssignBlock::serialize( netCDF::NcGroup & group ) const
{
 Block::serialize( group );

 auto n = group.addDim( "NItems" , f_N );
 auto r = group.addDim( "NClasses" , f_R );
 auto m = group.addDim( "NKnapsacks" , f_M );

 auto c = group.addVar( "Capacities" , netCDF::NcDouble() , m );
 auto p = group.addVar( "Profits" , netCDF::NcDouble() , n );
 auto w = group.addVar( "Weights" , netCDF::NcDouble() , n );
 auto k = group.addVar( "Classes" , netCDF::NcUint() , n );

 if( f_M )
  c.putVar( v_C.data() );
 if( f_N ) {
  p.putVar( v_P.data() );
  w.putVar( v_W.data() );
  k.putVar( v_K.data() );
  }

 }  // end( MultiKnapsackAssignBlock::serialize )

/*--------------------------------------------------------------------------*/

void MultiKnapsackAssignBlock::print( std::ostream & output ,
				      char vlvl ) const
{
 output << "MultiKnapsackAssignBlock with " << f_N << " items, " << f_R
	<< " classes and " << f_M << " knapsacks" << std::endl;
 if( ! vlvl )
  return;

 output << "capacities:";
 for( auto c : v_C )
  output << " " << c;
 output << std::endl << "item\tprofit\tweight\tclass" << std::endl;
 for( Index j = 0 ; j < f_N ; ++j )
  output << j << "\t" << v_P[ j ] << "\t" << v_W[ j ] << "\t" << v_K[ j ]
	 << std::endl;

 }  // end( MultiKnapsackAssignBlock::print )

/*--------------------------------------------------------------------------*/
/*-------------------------- PRIVATE METHODS -------------------------------*/
/*--------------------------------------------------------------------------*/

void MultiKnapsackAssignBlock::guts_of_destructor( void )
{
 // the Function of the linking Constraint are emptied before the
 // sub-Block, whose Variable they use, are deleted
 Constraint::clear( v_assign );
 Constraint::clear( v_class );
 Constraint::clear( v_select );
 reset_static_constraints();

 for( auto b : v_Block )
  delete b;
 v_Block.clear();

 v_Sk.clear();
 v_pos.clear();
 AR = 0;

 }  // end( MultiKnapsackAssignBlock::guts_of_destructor )

/*--------------------------------------------------------------------------*/

void MultiKnapsackAssignBlock::build( const std::string & prfx )
{
 v_Sk.assign( f_R , Subset() );
 v_pos.resize( f_N );
 for( Index j = 0 ; j < f_N ; ++j ) {
  if( v_K[ j ] >= f_R )
   throw( std::invalid_argument( prfx + "invalid class of item " +
				 std::to_string( j ) ) );
  v_pos[ j ] = v_Sk[ v_K[ j ] ].size();
  v_Sk[ v_K[ j ] ].push_back( j );
  }

 // one BinaryKnapsackBlock for each pair ( knapsack i , class k ), whose
 // first item is y_{ik}, with profit 0 and weight - C_i, and the other ones
 // are the items of class k, the capacity being 0
 v_Block.reserve( f_M * f_R );
 for( Index i = 0 ; i < f_M ; ++i )
  for( Index k = 0 ; k < f_R ; ++k ) {
   const auto & items = v_Sk[ k ];
   std::vector< double > W( items.size() + 1 );
   std::vector< double > P( items.size() + 1 );
   W[ 0 ] = - v_C[ i ];
   P[ 0 ] = 0;
   for( Index h = 0 ; h < items.size() ; ++h ) {
    W[ h + 1 ] = v_W[ items[ h ] ];
    P[ h + 1 ] = v_P[ items[ h ] ];
    }

   auto bkb = new BinaryKnapsackBlock( this );
   bkb->load( items.size() + 1 , 0 , std::move( W ) , std::move( P ) );
   v_Block.push_back( bkb );
   }

 // the formulation of the BlockConfig, if any
 if( asked_structure( nullptr ) == 1 )
  add_surrogate();

 }  // end( MultiKnapsackAssignBlock::build )

/*--------------------------------------------------------------------------*/

int MultiKnapsackAssignBlock::asked_structure( Configuration * strc ) const
{
 if( ( ! strc ) && f_BlockConfig )
  strc = f_BlockConfig->f_structure_Configuration;
 if( ! strc )
  return( -1 );

 auto sci = dynamic_cast< SimpleConfiguration< int > * >( strc );
 if( ( ! sci ) || ( sci->f_value < 0 ) || ( sci->f_value > 1 ) )
  throw( std::invalid_argument( "MultiKnapsackAssignBlock::set_structure: "
				"the structure is a SimpleConfiguration< int "
				">, 0 for the original formulation and 1 for "
				"the surrogate one" ) );
 return( sci->f_value );

 }  // end( MultiKnapsackAssignBlock::asked_structure )

/*--------------------------------------------------------------------------*/

void MultiKnapsackAssignBlock::add_surrogate( void )
{
 if( AR & HasSrg )  // the surrogate formulation is there already
  return;           // nothing to do

 // the profits go from the x_{ij} to the t_j
 for( Index i = 0 ; i < f_M ; ++i )
  for( Index k = 0 ; k < f_R ; ++k ) {
   auto bkb = get_knapsack( i , k );
   for( Index h = 0 ; h < v_Sk[ k ].size() ; ++h )
    bkb->chg_profit( 0 , h + 1 , eNoMod , eNoMod );
   }

 // the surrogate knapsack: sum_j W_j t_j <= sum_i C_i
 auto bkb = new BinaryKnapsackBlock( this );
 bkb->load( f_N , std::accumulate( v_C.begin() , v_C.end() , double( 0 ) ) ,
	    std::vector< double >( v_W ) , std::vector< double >( v_P ) );
 v_Block.push_back( bkb );

 AR |= HasSrg;

 }  // end( MultiKnapsackAssignBlock::add_surrogate )

/*--------------------------------------------------------------------------*/

void MultiKnapsackAssignBlock::remove_surrogate( void )
{
 if( ! ( AR & HasSrg ) )  // the original formulation is there already
  return;                 // nothing to do

 delete v_Block.back();
 v_Block.pop_back();

 // the profits go back from the t_j to the x_{ij}
 for( Index i = 0 ; i < f_M ; ++i )
  for( Index k = 0 ; k < f_R ; ++k ) {
   auto bkb = get_knapsack( i , k );
   for( Index h = 0 ; h < v_Sk[ k ].size() ; ++h )
    bkb->chg_profit( v_P[ v_Sk[ k ][ h ] ] , h + 1 , eNoMod , eNoMod );
   }

 AR &= ~HasSrg;

 }  // end( MultiKnapsackAssignBlock::remove_surrogate )

/*--------------------------------------------------------------------------*/
/*----------------- End File MultiKnapsackAssignBlock.cpp ------------------*/
/*--------------------------------------------------------------------------*/
